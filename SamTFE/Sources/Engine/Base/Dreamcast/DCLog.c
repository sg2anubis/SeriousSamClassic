/* Copyright (c) 2026 the Serious Sam Dreamcast port. GPL v2, as the engine.

Serial log in the background.

KallistiOS writes the serial port by polling: each character waits for room
in the port's 16-byte FIFO, and every write waits until the last character
has gone out. At 115200 baud that is about 0.09 ms a character, so a
100-character log line holds the game for ~9 ms (the Halo Dreamcast port
measured ~100 ms for one stats dump). Here the serial handler's write is
replaced with one that only copies the text into a ring buffer; a thread of
lower priority than the game sends it out a FIFO's worth at a time, so the
waiting happens while the game is blocked (waiting for the PowerVR or the
next frame) instead of in the middle of a frame.

Nothing is lost or reordered:
- If the ring is full, the writer drains it and writes the new text on the
  spot (as before: slow but complete).
- Inside an interrupt (KOS's crash dumps), and from the first line with
  "***" (our fatal errors, heap guard, stack traces) or an assert in it,
  everything queued is written out at once and the log goes back to writing
  directly, so a crash's last lines always reach the serial port.
- The watchdog's lines are written at once with everything before them: if
  the game is stuck in a loop, the lower-priority log thread never runs.

Only the "scif" device (the serial port, used by Flycast and real consoles
running from a disc or GDEMU) is redirected. */

#include <kos/dbgio.h>
#include <kos/thread.h>
#include <kos/mutex.h>
#include <arch/irq.h>
#include <dc/scif.h>
#include <string.h>

#define DCLOG_RING   (32 * 1024)   /* bytes queued at most */
#define DCLOG_CHUNK  16            /* one SCIF FIFO's worth a turn */

static char _achRing[DCLOG_RING];
static volatile unsigned _uHead = 0;   /* next byte written by the game */
static volatile unsigned _uTail = 0;   /* next byte sent to the port */
static volatile int _bQueued = 0;      /* 1 while text goes through the ring */
static mutex_t _mxPort = MUTEX_INITIALIZER;  /* one writer on the port at a time */

static int (*_pOrigWriteBuffer)(const uint8 *data, int len, int xlat) = NULL;
static int (*_pOrigWrite)(int c) = NULL;

static unsigned RingUsed(void) { return _uHead - _uTail; }

/* take up to ctMax queued bytes out of the ring (interrupts off: a few
   instructions) */
static int RingTake(char *pDst, int ctMax)
{
  irq_mask_t old = irq_disable();
  int ct = (int)RingUsed();
  if (ct > ctMax) ct = ctMax;
  for (int i = 0; i < ct; i++) {
    pDst[i] = _achRing[(_uTail + i) % DCLOG_RING];
  }
  _uTail += ct;
  irq_restore(old);
  return ct;
}

/* send everything queued, by the caller's thread (the port lock held or
   inside an interrupt) */
static void DrainDirect(void)
{
  char ach[256];
  int ct;
  while ((ct = RingTake(ach, sizeof(ach))) > 0) {
    _pOrigWriteBuffer((const uint8 *)ach, ct, 0);
  }
}

static int Contains(const uint8 *data, int len, const char *str)
{
  int ct = (int)strlen(str);
  for (int i = 0; i + ct <= len; i++) {
    if (memcmp(data + i, str, ct) == 0) return 1;
  }
  return 0;
}

/* 2: the start of a crash report - stop queueing for good
   1: the watchdog (the game may be stuck in a loop, starving the log thread)
      - write this one now, with everything before it
   0: queue it */
static int IsUrgent(const uint8 *data, int len)
{
  if (Contains(data, len, "***")) return 2;
  if (Contains(data, len, "ssert")) return 2;   /* "assert", "Assertion" */
  if (Contains(data, len, "watchdog")) return 1;
  return 0;
}

static void GoDirect(void)
{
  _bQueued = 0;
  if (irq_inside_int()) {
    DrainDirect();
  } else {
    mutex_lock(&_mxPort);
    DrainDirect();
    mutex_unlock(&_mxPort);
  }
}

void DCCrash_Remember(const uint8 *data, int len);   /* DCCrashScreen.c */

static int DCLogWriteBuffer(const uint8 *data, int len, int xlat)
{
  if (len <= 0) return 0;
  DCCrash_Remember(data, len);   /* last lines, for the on-screen crash report */
  int iUrgent = _bQueued ? IsUrgent(data, len) : 0;
  if (iUrgent == 2) GoDirect();

  if (!_bQueued || iUrgent || irq_inside_int()) {
    if (irq_inside_int()) {
      DrainDirect();
      return _pOrigWriteBuffer(data, len, xlat);
    }
    mutex_lock(&_mxPort);
    DrainDirect();
    int rv = _pOrigWriteBuffer(data, len, xlat);
    mutex_unlock(&_mxPort);
    return rv;
  }

  /* worst case every byte is a newline that becomes "\r\n" */
  irq_mask_t old = irq_disable();
  if (RingUsed() + (unsigned)len * 2 <= DCLOG_RING) {
    unsigned u = _uHead;
    for (int i = 0; i < len; i++) {
      if (xlat && data[i] == '\n') _achRing[u++ % DCLOG_RING] = '\r';
      _achRing[u++ % DCLOG_RING] = (char)data[i];
    }
    _uHead = u;
    irq_restore(old);
    return len;
  }
  irq_restore(old);

  /* ring full: write it all out now, in order */
  mutex_lock(&_mxPort);
  DrainDirect();
  int rv = _pOrigWriteBuffer(data, len, xlat);
  mutex_unlock(&_mxPort);
  return rv;
}

static int DCLogWrite(int c)
{
  uint8 b = (uint8)c;
  return DCLogWriteBuffer(&b, 1, 0) == 1 ? 1 : -1;
}

static void *DCLogThread(void *pParam)
{
  (void)pParam;
  char ach[DCLOG_CHUNK];
  for (;;) {
    if (!_bQueued) {
      thd_sleep(100);
      continue;
    }
    if (mutex_trylock(&_mxPort) != 0) {
      thd_sleep(2);
      continue;
    }
    int ct = RingTake(ach, sizeof(ach));
    if (ct > 0) {
      _pOrigWriteBuffer((const uint8 *)ach, ct, 0);
    }
    mutex_unlock(&_mxPort);
    if (ct < DCLOG_CHUNK) {
      thd_sleep(5);   /* nothing (more) to send: look again in a bit */
    } else {
      thd_pass();     /* more to send: let anything else ready run first */
    }
  }
  return NULL;
}

/* called once at start-up, before the game thread starts */
void DCLog_Start(void)
{
  if (_pOrigWriteBuffer != NULL) return;
  const char *strDev = dbgio_dev_get();
  if (strDev == NULL || strcmp(strDev, "scif") != 0) return;

  kthread_attr_t attr;
  memset(&attr, 0, sizeof(attr));
  attr.create_detached = true;
  attr.stack_size = 4096;
  attr.prio = PRIO_DEFAULT + 5;   /* below the game: runs while it waits */
  attr.label = "serial log";

  _pOrigWriteBuffer = dbgio_scif.write_buffer;
  _pOrigWrite = dbgio_scif.write;
  if (thd_create_ex(&attr, DCLogThread, NULL) == NULL) {
    _pOrigWriteBuffer = NULL;
    _pOrigWrite = NULL;
    return;
  }
  dbgio_scif.write_buffer = DCLogWriteBuffer;
  dbgio_scif.write = DCLogWrite;
  _bQueued = 1;
}

/* write out everything queued now (before halting, exiting, rebooting) */
void DCLog_Flush(void)
{
  if (_pOrigWriteBuffer == NULL) return;
  if (irq_inside_int()) { DrainDirect(); return; }
  mutex_lock(&_mxPort);
  DrainDirect();
  mutex_unlock(&_mxPort);
}
