/* Copyright (c) 2026 the Serious Sam Dreamcast port. GPL v2, as the engine.

Crash report on the TV screen.

Without a serial cable a real console shows nothing when the game stops: the
picture freezes, or the console drops back to its boot menu. This file keeps
the last lines of the log in memory and, when the game stops for good, turns
the PowerVR off and writes a report into the frame buffer with the BIOS font:
- out of memory, abort(), an assert or an uncaught exception (DCHalt in
  DCPosix.cpp),
- a CPU exception, such as reading from a bad or misaligned address (the
  handler below; KallistiOS would otherwise print to serial and reboot),
- no new frame for two minutes (the watchdog in SeriousSam.cpp).

The report lists code addresses found on the stack; turn them into function
names with
    sh-elf-addr2line -f -C -e build/serioussam.elf <addresses>

The report is drawn with interrupts off and the function never returns, so
nothing else can draw over it or change the video registers afterwards. */

#include <kos/dbgio.h>
#include <kos/thread.h>
#include <arch/irq.h>
#include <arch/arch.h>
#include <arch/types.h>
#include <dc/video.h>
#include <dc/biosfont.h>
#include <dc/pvr.h>
#include <dc/spu.h>
#include <stdio.h>
#include <string.h>

/* The screen: 640x480, 12x24-pixel characters, kept inside the area a CRT
   television shows (they cut off a few percent at each edge). */
#define SCREEN_W     640
#define MARGIN_X     32
#define MARGIN_Y     24
#define ROW_H        BFONT_HEIGHT
#define COLS         ((SCREEN_W - 2 * MARGIN_X) / BFONT_THIN_WIDTH)   /* 48 */

#define HIST_LINES   11
#define HIST_COLS    COLS

#define RGB565(r, g, b) ((uint32)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))

/* FPU error traps, counted by OnFpuTrap (end of this file) */
volatile unsigned int  DC_ctFpuTraps = 0;
volatile unsigned int  DC_ctFpuSlotTraps = 0;
volatile unsigned long DC_ulFpuTrapFirstPC = 0;
volatile unsigned long DC_ulFpuTrapLastPC = 0;

/* ---------------------------------------------------------------------------
   The last lines of the log */

static char _aachHist[HIST_LINES][HIST_COLS + 1];
static int  _iHistNext = 0;          /* slot the next finished line goes in */
static int  _ctHist = 0;             /* lines kept so far (up to HIST_LINES) */
static char _achLine[HIST_COLS + 1]; /* the line being written */
static int  _ctLine = 0;

static void CommitLine(void)
{
  if (_ctLine == 0) return;
  _achLine[_ctLine] = '\0';
  /* every line of the port starts with "SSDC: " - not worth the room */
  const char *str = _achLine;
  if (strncmp(str, "SSDC: ", 6) == 0) str += 6;
  strncpy(_aachHist[_iHistNext], str, HIST_COLS);
  _aachHist[_iHistNext][HIST_COLS] = '\0';
  _iHistNext = (_iHistNext + 1) % HIST_LINES;
  if (_ctHist < HIST_LINES) _ctHist++;
  _ctLine = 0;
}

/* called by the serial log (DCLog.c) with everything written to it */
void DCCrash_Remember(const uint8 *data, int len)
{
  irq_mask_t old = irq_disable();
  for (int i = 0; i < len; i++) {
    char c = (char)data[i];
    if (c == '\r') continue;
    if (c == '\n') { CommitLine(); continue; }
    if (c == '\t') c = ' ';
    if ((unsigned char)c < 32 || (unsigned char)c > 126) c = '?';
    if (_ctLine < HIST_COLS) _achLine[_ctLine++] = c;
  }
  irq_restore(old);
}

/* ---------------------------------------------------------------------------
   Code addresses on the stack. Without frame pointers there is no proper
   stack trace; words on the stack that point into the program's code are
   mostly return addresses, which is what addr2line needs. */

extern char _executable_start;   /* __executable_start in the KOS linker script */
extern char _etext;              /* __etext: end of the code */

static int ScanStack(uint32 ulSP, uint32 *aulOut, int ctMax)
{
  /* a stack pointer outside main RAM (16 or 32 MB) or misaligned is garbage */
  if ((ulSP & 3) != 0 || ulSP < 0x8c000000u || ulSP >= _arch_mem_top) return 0;
  uint32 ulCodeLo = (uint32)&_executable_start;
  uint32 ulCodeHi = (uint32)&_etext;
  uint32 ulEnd = ulSP + 16 * 1024;
  if (ulEnd > _arch_mem_top) ulEnd = _arch_mem_top;
  int ct = 0;
  for (const uint32 *p = (const uint32 *)ulSP; (uint32)p < ulEnd && ct < ctMax; p++) {
    uint32 ul = *p;
    if (ul < ulCodeLo || ul >= ulCodeHi || (ul & 1) != 0) continue;
    if (ct > 0 && aulOut[ct - 1] == ul) continue;
    aulOut[ct++] = ul;
  }
  return ct;
}

/* ---------------------------------------------------------------------------
   The report */

static void Text(int iRow, uint32 ulColour, const char *str)
{
  char ach[COLS + 1];
  strncpy(ach, str, COLS);
  ach[COLS] = '\0';
  uint16 *pDst = vram_s + (MARGIN_Y + iRow * ROW_H) * SCREEN_W + MARGIN_X;
  bfont_draw_str_ex(pDst, SCREEN_W, ulColour, 0, 16, false, ach);
}

#ifdef DC_R8_DIAGNOSTIC
/* Assembly probes share this 17-word snapshot. This build runs
   ActiveActions and SetDesiredTranslation on one gameplay thread. */
volatile uint32 DCR8Trace[17];
#endif

static volatile int _bShowing = 0;

static void ShowCrash(const char *strWhat, const char *strDetail, uint32 ulSP,
                      const irq_context_t *context)
{
  /* a second crash while the first is being reported: leave the screen to
     the first one */
  if (_bShowing) {
    if (irq_inside_int()) for (;;) {}
    for (;;) thd_sleep(1000);
  }
  _bShowing = 1;

  uint32 aulAddr[10];
  int ctAddr = ScanStack(ulSP, aulAddr, 10);

  /* the same report on the serial port, for emulators and serial cables.
     Written before interrupts go off: the serial log may have to wait for
     its lock, which needs the other threads to run. */
  dbgio_printf("*** SSDC: crash screen: %s\n", strWhat);
  if (strDetail != NULL) dbgio_printf("*** SSDC: %s\n", strDetail);
  dbgio_printf("*** SSDC: code addresses on the stack:");
  for (int i = 0; i < ctAddr; i++) dbgio_printf(" %08lx", (unsigned long)aulAddr[i]);
  dbgio_printf("\n");

  irq_disable();          /* for good: no thread or interrupt runs again */

  /* stop drawing and sound (as KallistiOS's own arch_abort does), then show
     a plain frame buffer */
  PVR_SET(PVR_RESET, PVR_RESET_ALL);
  PVR_SET(PVR_RESET, PVR_RESET_NONE);
  spu_disable();
  vid_set_mode(DM_640x480, PM_RGB565);
  vid_clear(0, 0, 72);
  bfont_set_encoding(BFONT_CODE_ISO8859_1);

  const uint32 ulYellow = RGB565(255, 230, 64);
  const uint32 ulWhite  = RGB565(255, 255, 255);
  const uint32 ulCyan   = RGB565(120, 230, 255);
  const uint32 ulGrey   = RGB565(170, 170, 190);

  char ach[COLS + 1];
  Text(0, ulYellow, "SERIOUS SAM STOPPED - photo this screen");
  Text(1, ulWhite, strWhat);
  if (strDetail != NULL) Text(2, ulWhite, strDetail);

  int addressRow = 3;
  if (context != NULL) {
    snprintf(ach, sizeof(ach), "R8 %08lx SP %08lx FPU %08lx",
             (unsigned long)context->r[8], (unsigned long)ulSP,
             (unsigned long)context->fpscr);
    Text(addressRow++, ulYellow, ach);
    if ((ulSP & 3) == 0 && ulSP >= 0x8c000040u && ulSP < _arch_mem_top) {
      const volatile uint32 *sp = (const volatile uint32 *)ulSP;
      snprintf(ach, sizeof(ach), "SP-48 %08lx SP-64 %08lx",
               (unsigned long)sp[-12], (unsigned long)sp[-16]);
      Text(addressRow++, ulYellow, ach);
#ifdef DC_R8_DIAGNOSTIC
      snprintf(ach, sizeof(ach), "R8 trace %lu slot %08lx now %08lx",
               (unsigned long)DCR8Trace[6], (unsigned long)DCR8Trace[1],
               (unsigned long)sp[-1]);
      Text(addressRow++, ulYellow, ach);
      snprintf(ach, sizeof(ach), "In %08lx saved %08lx exit %08lx",
               (unsigned long)DCR8Trace[0], (unsigned long)DCR8Trace[2],
               (unsigned long)DCR8Trace[5]);
      Text(addressRow++, ulYellow, ach);
      snprintf(ach, sizeof(ach), "Move before %08lx after %08lx",
               (unsigned long)DCR8Trace[3], (unsigned long)DCR8Trace[4]);
      Text(addressRow++, ulYellow, ach);
      snprintf(ach, sizeof(ach), "Mid %lu sound %08lx anim %08lx",
               (unsigned long)DCR8Trace[10], (unsigned long)DCR8Trace[8],
               (unsigned long)DCR8Trace[9]);
      Text(addressRow++, ulYellow, ach);
      snprintf(ach, sizeof(ach), "Near -12/-8/-4 %08lx %08lx %08lx",
               (unsigned long)DCR8Trace[11], (unsigned long)DCR8Trace[12],
               (unsigned long)DCR8Trace[13]);
      Text(addressRow++, ulYellow, ach);
      snprintf(ach, sizeof(ach), "Near +4/+8/+12 %08lx %08lx %08lx",
               (unsigned long)DCR8Trace[14], (unsigned long)DCR8Trace[15],
               (unsigned long)DCR8Trace[16]);
      Text(addressRow++, ulYellow, ach);
#endif
    }
  }

  /* five addresses a row: "8c0123ab " is 9 characters */
  for (int iRow = 0; iRow < 2; iRow++) {
    int i0 = iRow * 5;
    if (i0 >= ctAddr) break;
    int ct = 0;
    for (int i = i0; i < ctAddr && i < i0 + 5; i++) {
      ct += snprintf(ach + ct, sizeof(ach) - ct, "%08lx ", (unsigned long)aulAddr[i]);
    }
    Text(addressRow + iRow, ulCyan, ach);
  }

  const int logHeaderRow = addressRow + 2;
  Text(logHeaderRow, ulGrey, "Last lines of the log:");
  /* the line still being written (no newline yet) counts as the newest */
  if (_ctLine > 0) CommitLine();
  const int maxLogRows = 16 - logHeaderRow;
  const int logRows = _ctHist < maxLogRows ? _ctHist : maxLogRows;
  int iFirst = (_iHistNext - logRows + HIST_LINES) % HIST_LINES;
  for (int i = 0; i < logRows; i++) {
    Text(logHeaderRow + 1 + i, ulWhite, _aachHist[(iFirst + i) % HIST_LINES]);
  }

  /* FPU error traps so far (see OnFpuTrap below) */
  snprintf(ach, sizeof(ach), "FPU traps %u slot %u pc %08lx %08lx",
           DC_ctFpuTraps, DC_ctFpuSlotTraps,
           DC_ulFpuTrapFirstPC, DC_ulFpuTrapLastPC);
  Text(17, DC_ctFpuTraps ? ulYellow : ulGrey, ach);
  Text(18, ulGrey, "Turn the console off to restart.");
  for (;;) {}
}

void DCCrash_Show(const char *strWhat, const char *strDetail, uint32 ulSP)
{
  ShowCrash(strWhat, strDetail, ulSP, NULL);
}

/* ---------------------------------------------------------------------------
   CPU exceptions nobody handles (KallistiOS would print the registers on the
   serial port and reboot) */

static const char *ExceptionName(irq_t code)
{
  switch (code) {
    case EXC_DATA_ADDRESS_READ:  return "bad address (read)";
    case EXC_DATA_ADDRESS_WRITE: return "bad address (write)";
    case EXC_DTLB_MISS_READ:     return "TLB miss (read)";
    case EXC_DTLB_MISS_WRITE:    return "TLB miss (write)";
    case EXC_ILLEGAL_INSTR:      return "illegal instruction";
    case EXC_SLOT_ILLEGAL_INSTR: return "illegal slot instruction";
    case EXC_GENERAL_FPU:        return "FPU disabled";
    case EXC_FPU:                return "FPU exception";
    default:                     return "CPU exception";
  }
}

static void OnUnhandledException(irq_t code, irq_context_t *pctx, void *pData)
{
  (void)pData;
  uint32 ulTEA = *(volatile uint32 *)0xff00000c;   /* address that faulted */
  char achWhat[COLS + 1], achDetail[COLS + 1];
  snprintf(achWhat, sizeof(achWhat), "%s, code %03lx", ExceptionName(code), (unsigned long)code);
  snprintf(achDetail, sizeof(achDetail), "pc %08lx pr %08lx addr %08lx",
           (unsigned long)pctx->pc, (unsigned long)pctx->pr, (unsigned long)ulTEA);
  dbgio_printf("*** SSDC: unhandled %s: pc=%08lx pr=%08lx address=%08lx r15=%08lx\n",
               achWhat, (unsigned long)pctx->pc, (unsigned long)pctx->pr,
               (unsigned long)ulTEA, (unsigned long)pctx->r[15]);
  dbgio_printf("*** SSDC: fpscr=%08lx sr=%08lx callee-saved r8-r14:",
               (unsigned long)pctx->fpscr, (unsigned long)pctx->sr);
  for (int i = 8; i <= 14; ++i) dbgio_printf(" %08lx", (unsigned long)pctx->r[i]);
  dbgio_printf("\n");
  const uint32 sp = pctx->r[15];
  if ((sp & 3) == 0 && sp >= 0x8c000040u && sp < _arch_mem_top) {
    const volatile uint32 *words = (const volatile uint32 *)sp;
    dbgio_printf("*** SSDC: SP-64 through SP-4:");
    for (int i = -16; i < 0; ++i) dbgio_printf(" %08lx", (unsigned long)words[i]);
    dbgio_printf("\n");
  }
  ShowCrash(achWhat, achDetail, sp, pctx);
}

/* ---------------------------------------------------------------------------
   FPU error traps (exception 120)

   KallistiOS 2.2.2 starts every new thread with FPSCR = 0 (fixed upstream
   in fcfa7d86, "irq: Inherit FPSCR in new thread contexts"). The main thread
   gets 00040000, but our game thread is a new thread, so DN is clear and on a
   real SH-4 any float operation on a denormal number traps (emulators such as
   Flycast don't). KallistiOS's default handler only does pc += 2: it skips
   the instruction and leaves its result register unchanged. In a branch
   delay slot the saved pc is the branch, not the slot, so the skip drops the
   branch itself: an rts that doesn't return, a jsr that isn't made, a bt/s
   that falls through. The game thread now gets the main thread's FPSCR
   (SeriousSam.cpp; "kosfpscr" in DCOPTS.TXT keeps the old 0 for a test).

   This handler does what the KallistiOS one does, and counts: how many traps,
   how many hit a delayed branch, and the first and last pc. The crash screen
   shows them and the watchdog logs them. Nothing is printed here: this runs
   in the exception handler. */

/* 1 if the 16-bit SH-4 instruction has a delay slot */
static int IsDelayedBranch(uint16 uw)
{
  if (uw == 0x000b || uw == 0x002b) return 1;          /* rts, rte */
  if ((uw & 0xf0ff) == 0x0003 || (uw & 0xf0ff) == 0x0023) return 1;  /* bsrf, braf */
  if ((uw & 0xf0ff) == 0x400b || (uw & 0xf0ff) == 0x402b) return 1;  /* jsr, jmp */
  if ((uw & 0xf000) == 0xa000 || (uw & 0xf000) == 0xb000) return 1;  /* bra, bsr */
  if ((uw & 0xff00) == 0x8d00 || (uw & 0xff00) == 0x8f00) return 1;  /* bt/s, bf/s */
  return 0;
}

static void OnFpuTrap(irq_t code, irq_context_t *pctx, void *pData)
{
  (void)code;
  (void)pData;
  const unsigned long ulPC = (unsigned long)pctx->pc;
  if (DC_ctFpuTraps == 0) DC_ulFpuTrapFirstPC = ulPC;
  DC_ulFpuTrapLastPC = ulPC;
  DC_ctFpuTraps++;
  if ((ulPC & 1) == 0 && ulPC >= 0x8c000000 && ulPC < 0x8d000000 &&
      IsDelayedBranch(*(const volatile uint16 *)ulPC)) {
    DC_ctFpuSlotTraps++;
  }
  pctx->pc += 2;   /* the same as KallistiOS's irq_def_fpu */
}

/* called once at start-up */
void DCCrash_Install(void)
{
  irq_set_handler(EXC_UNHANDLED_EXC, OnUnhandledException, NULL);
  irq_set_handler(EXC_FPU, OnFpuTrap, NULL);
}
