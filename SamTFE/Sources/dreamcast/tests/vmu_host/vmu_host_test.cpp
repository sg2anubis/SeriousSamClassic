// Host test for DCVmu.cpp's VMU screens with stand-in KallistiOS calls.
#include <stdio.h>
#include <vector>
#include <assert.h>
#include <string.h>
#include "Engine/Base/Dreamcast/DCVmu.cpp"

static uint64_t g_us = 1000000;
uint64_t timer_us_gettime64(void) { return g_us; }
static void Advance(int ms) { g_us += (uint64_t)ms * 1000; }

static int g_bDeadVmu1 = 0;   // the VMU in slot 2 was pulled out: never answers
static maple_device_t g_devs[2];
static int g_ctDevs = 2;
static int g_ctQueued = 0;
static unsigned char g_lastLcd[2][192];
maple_device_t *maple_enum_type(int n, uint32_t func)
{
  (void)func;
  return n < g_ctDevs ? &g_devs[n] : NULL;
}
maple_device_t *maple_enum_dev(int p, int u)
{
  for (int i = 0; i < g_ctDevs; i++) if (g_devs[i].port == p && g_devs[i].unit == u) return &g_devs[i];
  return NULL;
}
int maple_frame_lock(maple_frame_t *f)
{
  if (f->queued || f->state != MAPLE_FRAME_VACANT) return -1;
  f->state = MAPLE_FRAME_UNSENT;
  return 0;
}
void maple_frame_unlock(maple_frame_t *f) { assert(f->state == MAPLE_FRAME_RESPONDED); f->state = MAPLE_FRAME_VACANT; }
void maple_frame_init(maple_frame_t *f) { assert(f->state == MAPLE_FRAME_UNSENT); f->send_buf = NULL; f->callback = NULL; }
struct maple_state_str maple_state;
int maple_queue_frame(maple_frame_t *f)
{
  assert(!f->queued && f->state == MAPLE_FRAME_UNSENT);
  f->queued = 1;   // stays UNSENT until the vblank handler sends it
  g_ctQueued++;
  return 0;
}
static uint32_t g_aulBeep[2];      // what each beeper plays
static int g_ctBeepChanges = 0;
static void BeepHeard(int i, uint32_t ul) { g_aulBeep[i] = ul; if (i == 0) g_ctBeepChanges++; }
static int g_bNoVblank = 0;   // the vblank handler stopped: nothing is sent
static int g_bNoDmaEnd = 0;   // frames sent, but the DMA hasn't finished
// the maple interrupts: vblank sends queued frames (the DMA copies send_buf),
// DMA completion answers every sent frame
static void Vblank(void)
{
  if (g_bNoVblank) return;
  maple_state.vbl_cntr++;
  if (!maple_state.dma_in_progress) {
    int ct = 0;
    for (int i = 0; i < g_ctDevs; i++) {
      maple_frame_t *f = &g_devs[i].frame;
      if (!f->queued || f->state != MAPLE_FRAME_UNSENT) continue;
      const uint32_t *p = (const uint32_t *)f->send_buf;
      assert(f->dst_port == g_devs[i].port && f->dst_unit == g_devs[i].unit);
      if (f->cmd == MAPLE_COMMAND_SETCOND) {
        assert(f->length == 2 && p[0] == MAPLE_FUNC_CLOCK);
        if (!(i == 1 && g_bDeadVmu1)) BeepHeard(i, p[1]);
      } else {
        assert(f->cmd == MAPLE_COMMAND_BWRITE && f->length == 50 && p[0] == MAPLE_FUNC_LCD && p[1] == 0);
        if (!(i == 1 && g_bDeadVmu1)) memcpy(g_lastLcd[i], p + 2, 192);   // a pulled VMU shows nothing
      }
      f->state = MAPLE_FRAME_SENT;
      ct++;
    }
    if (ct) maple_state.dma_in_progress = 1;
  }
  if (g_bNoDmaEnd || !maple_state.dma_in_progress) return;
  maple_state.dma_cntr++;
  maple_state.dma_in_progress = 0;
  for (int i = 0; i < g_ctDevs; i++) {
    maple_frame_t *f = &g_devs[i].frame;
    if (!f->queued || f->state != MAPLE_FRAME_SENT) continue;
    f->queued = 0;   // answered, or "no response" from a pulled VMU
    f->state = MAPLE_FRAME_RESPONDED;
    f->callback(NULL, f);
  }
}
static int g_ctRemoved = 0, g_bIrqOff = 0;
int maple_queue_remove(maple_frame_t *f) { assert(g_bIrqOff); if (!f->queued) return -1; f->queued = 0; g_ctRemoved++; return 0; }
irq_mask_t irq_disable(void) { g_bIrqOff = 1; return 7; }
void irq_restore(irq_mask_t m) { assert(m == 7); g_bIrqOff = 0; }
static int g_ctPass = 0;
void thd_pass(void) { g_ctPass++; Advance(1); Vblank(); }
static int g_ctFileWrites = 0;
static std::vector<unsigned char> g_vFile;   // the last file written
int vmufs_write(maple_device_t *dev, const char *name, void *buf, int size, int flags)
{
  (void)dev; (void)buf; (void)size; (void)flags;
  assert(_bVmuFileBusy);
  for (int i = 0; i < g_ctDevs; i++) assert(g_devs[i].frame.state == MAPLE_FRAME_VACANT);
  printf("  vmufs_write(%s, %d B) with every frame idle\n", name, size);
  g_vFile.assign((unsigned char *)buf, (unsigned char *)buf + size);
  g_ctFileWrites++;
  return 0;
}
// the VMU writer thread: made, but it only runs when the test says so (the
// write "takes" as long as the test likes), or when the game waits for it
static kthread_t g_thd; static int g_ctThreads = 0, g_bNoThreads = 0;
kthread_t *thd_create_ex(const kthread_attr_t *attr, void *(*routine)(void *), void *param)
{
  assert(attr->stack_size >= 8192 && !attr->create_detached);
  if (g_bNoThreads) return NULL;
  assert(g_ctThreads == 0 || g_thd.bRan);   // one writer at a time
  g_thd.routine = routine; g_thd.param = param; g_thd.bRan = 0; g_ctThreads++;
  return &g_thd;
}
static void RunWriter(void) { if (g_ctThreads && !g_thd.bRan) { g_thd.bRan = 1; g_thd.routine(g_thd.param); } }
int thd_join(kthread_t *t, void **) { assert(t == &g_thd); RunWriter(); return 0; }
static int g_ctSleeps = 0;
void thd_sleep(unsigned ms) { g_ctSleeps++; Advance(ms); RunWriter(); }
static int g_bReadBack = 0;
int vmufs_read(maple_device_t *, const char *, void **ppv, int *pct)
{
  if (!g_bReadBack) return -1;
  void *pv = malloc(g_vFile.size()); memcpy(pv, g_vFile.data(), g_vFile.size());
  *ppv = pv; *pct = (int)g_vFile.size();
  return 0;
}
int vmufs_free_blocks(maple_device_t *) { return 100; }

// the picture on VMU 'i', turned back the right way up
static void Shown(int i, unsigned char *img)
{
  for (int k = 0; k < 192; k++) {
    unsigned char b = g_lastLcd[i][191 - k], r = 0;
    for (int bit = 0; bit < 8; bit++) r |= ((b >> bit) & 1) << (7 - bit);
    img[k] = r;
  }
}
static FILE *g_fOut;
static void Dump(const char *name)
{
  unsigned char img[192];
  Shown(0, img);
  assert(memcmp(g_lastLcd[0], g_lastLcd[1], 192) == 0);
  printf("--- %s\n", name);
  fprintf(g_fOut, "%s\n", name);
  for (int y = 0; y < 32; y++) {
    char line[49];
    for (int x = 0; x < 48; x++) line[x] = (img[y * 6 + x / 8] & (0x80 >> (x % 8))) ? '#' : '.';
    line[48] = 0;
    printf("%s\n", line);
    fprintf(g_fOut, "%s\n", line);
  }
}

static void Frame(int ms) { Advance(ms); DCVmu_Poll(); Vblank(); }
static DCVmuStatus Stat(int h, int a, int ammo, int w)
{
  DCVmuStatus st; memset(&st, 0, sizeof(st));
  st.health = h; st.armor = a; st.ammo = ammo; st.weapon = w;
  st.secretsTotal = 7; st.bossPercent = -1; st.bossCount = -1;
  return st;
}

int main()
{
  g_fOut = fopen("screens.txt", "w");
  g_devs[0].port = 0; g_devs[0].unit = 1;
  g_devs[1].port = 0; g_devs[1].unit = 2;
  for (int i = 0; i < 2; i++) {
    maple_devinfo_t &di = g_devs[i].info;
    di.functions = 0x0e000000; di.function_data[0] = 0x7e7e3f40; di.function_data[1] = 0x00051000; di.function_data[2] = 0x000f4100;
    memset(di.product_name, ' ', 30); memcpy(di.product_name, "Visual Memory", 13);
    memset(di.product_license, ' ', 60); memcpy(di.product_license, "Produced By or Under License From SEGA ENTERPRISES,LTD.", 55);
    di.standby_power = 124; di.max_power = 130;
  }

  // menus: no player state yet
  Frame(16); Frame(300);
  Dump("Title (menus)");

  // loading
  DCVmu_Loading(0.0f); Vblank(); Dump("Loading 0%");
  int q = g_ctQueued;
  Advance(100); DCVmu_Loading(0.2f); Vblank();
  assert(g_ctQueued == q);   // throttled
  Advance(200); DCVmu_Loading(0.37f); Vblank(); Dump("Loading 37%");
  Advance(10); DCVmu_Loading(1.0f); Vblank(); Dump("Loading 100%");

  // the next loading step starts at 0% in the same millisecond (even, so
  // "now | 1" is ahead of the clock): the update in flight must be left alone
  g_us = (g_us / 2000 + 1) * 2000;
  int ctRemoved0 = g_ctRemoved;
  DCVmu_Loading(1.0f); DCVmu_Loading(0.0f); DCVmu_Loading(1.0f);
  assert(g_ctRemoved == ctRemoved0 && !_bShownValid);   // second picture waits for the VMU
  Vblank(); Advance(1); DCVmu_Loading(1.0f); Vblank();
  assert(_bShownValid);
  printf("loading steps in the same millisecond: nothing freed - ok\n");

  // play: the loading bar stays a second, then the status shows
  DCVmuStatus st = Stat(100, 50, 250, 6);
  DCVmu_SetStatus(&st); Frame(300);
  unsigned char img[192]; Shown(0, img);
  DCVmu_SetStatus(&st); Frame(800);
  DCVmu_SetStatus(&st); Frame(300);
  Dump("Status: health 100, armor 50, tommy gun 250");

  // nothing changed: nothing is sent, until the 2 s refresh
  q = g_ctQueued;
  for (int i = 0; i < 5; i++) { DCVmu_SetStatus(&st); Frame(300); }
  printf("sends in 1.5 s with nothing changing: %d\n", g_ctQueued - q);
  assert(g_ctQueued - q <= 2);

  // the minigun firing: ammo changes every frame, the screen 4x a second
  q = g_ctQueued;
  for (int i = 0; i < 60; i++) { st.ammo--; DCVmu_SetStatus(&st); Frame(50); }
  printf("sends in 3 s of firing (2 VMUs): %d\n", g_ctQueued - q);
  assert(g_ctQueued - q <= 2 * 13);

  DCVmuStatus stKnife = Stat(200, 0, -1, 1);
  DCVmu_SetStatus(&stKnife); Frame(300);
  Dump("Status: 200 health, no armor, knife");

  DCVmuStatus stLow = Stat(7, 0, 12, 8);
  g_us = ((g_us / 800000 + 2) * 800000 + 50000) - 300000;   // lands on "heart on"
  DCVmu_SetStatus(&stLow); Frame(300);
  Dump("Status: low health (heart on)");
  DCVmu_SetStatus(&stLow); Frame(400);
  Dump("Status: low health (heart off)");

  // a busy VMU (another frame in flight) is skipped and gets the picture next time
  maple_frame_t *f = &g_devs[1].frame;
  maple_frame_lock(f); maple_frame_init(f);
  f->cmd = MAPLE_COMMAND_BWRITE; f->length = 50; f->dst_port = 0; f->dst_unit = 2;
  static uint32_t aulOther[64]; aulOther[0] = MAPLE_FUNC_LCD; f->send_buf = aulOther; f->callback = LcdSentCallback;
  maple_queue_frame(f);
  DCVmu_SetStatus(&st); Advance(300); DCVmu_Poll();
  assert(!_bShownValid);
  Vblank();
  DCVmu_SetStatus(&st); Frame(300);
  assert(_bShownValid);
  printf("busy VMU: picture resent next frame - ok\n");

  // a checkpoint write waits for screen updates in flight
  DCCheckpoint cp; memset(&cp, 0, sizeof(cp)); strcpy(cp.level, "Levels/02_SandCanyon.wld");
  st.health = 99; DCVmu_SetStatus(&st); Advance(300); DCVmu_Poll();   // frame in flight now
  DCCheckpoint_Store(&cp);
  Advance(16); DCVmu_Poll();          // update in flight: the write waits
  assert(g_ctFileWrites == 0 && _bCheckpointDirty);
  Vblank(); Advance(16); DCVmu_Poll();   // answered: written now
  assert(g_ctFileWrites == 1 && g_ctPass == 0);
  printf("checkpoint write waited a frame for the screens, no spinning - ok\n");

  // a VMU pulled out: the DMA still answers ("no response"), nothing is freed
  g_bDeadVmu1 = 1;
  for (int i = 0; i < 4; i++) { st.health = 90 + i; DCVmu_SetStatus(&st); Frame(300); }
  assert(g_ctRemoved == 0 && g_devs[1].frame.state == MAPLE_FRAME_VACANT);
  g_bDeadVmu1 = 0;
  printf("pulled VMU: answered by the DMA, nothing freed - ok\n");

  // the DMA end is late: sent frames are never touched, the save waits
  g_bNoDmaEnd = 1;
  st.health = 80; DCVmu_SetStatus(&st); Frame(300);       // sent, no answer
  assert(g_devs[0].frame.state == MAPLE_FRAME_SENT);
  int ctWrites = g_ctFileWrites;
  cp.difficulty = 2; DCCheckpoint_Store(&cp);
  for (int i = 0; i < 4; i++) { DCVmu_SetStatus(&st); Frame(300); }
  assert(g_ctRemoved == 0 && g_ctFileWrites == ctWrites && _bCheckpointDirty);
  assert(g_devs[0].frame.state == MAPLE_FRAME_SENT && g_devs[0].frame.queued);
  g_bNoDmaEnd = 0;
  DCVmu_SetStatus(&st); Frame(16);    // the answer comes; the next frame saves
  DCVmu_SetStatus(&st); Frame(16);
  assert(g_ctFileWrites == ctWrites + 1);
  printf("late answer: sent frame left alone, checkpoint saved after it - ok\n");

  // the vblank handler stops: a never-sent update is taken back after 500 ms
  g_bNoVblank = 1;
  st.health = 70; DCVmu_SetStatus(&st); Frame(300);       // queued, UNSENT
  assert(g_devs[0].frame.state == MAPLE_FRAME_UNSENT && g_devs[0].frame.queued);
  st.health = 71; DCVmu_SetStatus(&st); Frame(300);       // 300 ms: left
  assert(g_ctRemoved == 0);
  st.health = 72; DCVmu_SetStatus(&st); Frame(300);       // 600 ms: taken back, queued again
  assert(g_ctRemoved == 2 && g_devs[0].frame.queued);
  // a save meanwhile: the new update is taken back after 500 ms, then it writes
  ctWrites = g_ctFileWrites;
  DCVmu_SaveSettings();   // nothing on the RAM disk here: writes an empty settings file
  printf("  (settings write with the vblank stopped: %d)\n", g_ctFileWrites - ctWrites);
  assert(g_ctFileWrites == ctWrites + 1 && g_ctRemoved == 4);
  g_bNoVblank = 0;
  DCVmu_SetStatus(&st); Frame(300);
  assert(_bShownValid);
  printf("vblank stopped: unsent updates taken back, save went through - ok\n");

  // the Kamikaze warning: a Kamikaze runs at Sam from 60 m at ~14 m/s,
  // steering every 0.5 s (every 0.1 s within 10 m)
  {
    float fDist = 60.0f;
    int ctOn = 0, ctFrames = 0, bScreenShot = 0, bCloseShot = 0;
    uint32_t ulLastTone = 0; int ctPitchSwaps = 0;
    uint64_t tmNextReport = g_us / 1000;
    for (int f = 0; fDist > 2.5f; f++) {
      const uint64_t tmNow = g_us / 1000;
      if (tmNow >= tmNextReport) {
        DCVmu_KamikazeNear(fDist);
        tmNextReport = tmNow + (fDist < 10 ? 100 : 500);
      }
      DCVmu_SetStatus(&st); Frame(50);
      fDist -= 14.0f * 0.05f;
      ctFrames++;
      if (g_aulBeep[0]) {
        ctOn++;
        if (ulLastTone && g_aulBeep[0] != ulLastTone) ctPitchSwaps++;
        ulLastTone = g_aulBeep[0];
      }
      if (!bScreenShot && fDist < 30 && !((g_us / 1000 / 250) & 1)) {
        unsigned char im[192]; Shown(0, im);
        if (im[0] == 0) { Dump("Kamikaze warning (far)"); bScreenShot = 1; }
      }
      if (!bCloseShot && fDist < 8) { Dump("Kamikaze warning (close, flashing)"); bCloseShot = 1; }
    }
    printf("kamikaze run: %d frames, beeper on %d, pitch changes %d, beep commands %d\n",
           ctFrames, ctOn, ctPitchSwaps, g_ctBeepChanges);
    assert(ctOn > 0 && ctPitchSwaps > 2 && ctOn < ctFrames);
    // it blew up: no more reports; quiet again within 800 ms
    for (int i = 0; i < 20; i++) { DCVmu_SetStatus(&st); Frame(50); }
    assert(g_aulBeep[0] == 0 && g_aulBeep[1] == 0);
    unsigned char im[192]; Shown(0, im); unsigned char ref[192]; memset(ref, 0, 192);
    DrawStatusScreen(ref, &_stStatus, 0);
    assert(memcmp(im, ref, 192) == 0);
    printf("kamikaze gone: beepers quiet, status screen back - ok\n");
    // beeps off: the screen still warns, the beepers stay quiet
    dc_bVmuBeep = 0;
    for (int i = 0; i < 10; i++) { DCVmu_KamikazeNear(20.0f); DCVmu_SetStatus(&st); Frame(50); }
    assert(g_aulBeep[0] == 0);
    dc_bVmuBeep = 1;
    for (int i = 0; i < 4; i++) { DCVmu_KamikazeNear(20.0f); DCVmu_SetStatus(&st); Frame(50); }
    DCVmu_Loading(0.0f); Vblank();   // a level load silences it at once
    assert(g_aulBeep[0] == 0);
    printf("beeps off / level load: quiet - ok\n");
    // too far: no warning
    for (int i = 0; i < 20; i++) { DCVmu_KamikazeNear(80.0f); DCVmu_SetStatus(&st); Frame(50); }
    assert(g_aulBeep[0] == 0 && !KamikazeWarning(g_us / 1000));
    printf("kamikaze 80 m away: no warning - ok\n");
  }

  // --- events
  {
    st = Stat(100, 50, 250, 6); st.kills = 23;
    for (int i = 0; i < 3; i++) { DCVmu_SetStatus(&st); Frame(100); }
    // a secret: screen + rising chime, then back to the status after 2.5 s
    int ctBeeps0 = g_ctBeepChanges;
    st.secrets = 3; DCVmu_SetStatus(&st); Frame(50);
    std::vector<uint32_t> tones;
    for (int i = 0; i < 12; i++) { DCVmu_SetStatus(&st); Frame(50); if (tones.empty() || tones.back() != g_aulBeep[0]) tones.push_back(g_aulBeep[0]); }
    Dump("Secret found");
    printf("secret chime tones:"); for (uint32_t t : tones) printf(" %02x", (unsigned)(t & 0xff)); printf("\n");
    assert(tones.size() >= 3 && (tones[0] & 0xff) == 0xF0 && g_aulBeep[0] == 0);
    for (int i = 0; i < 50; i++) { DCVmu_SetStatus(&st); Frame(50); }
    unsigned char im[192], ref[192]; Shown(0, im); memset(ref, 0, 192); DrawStatusScreen(ref, &st, 0);
    assert(memcmp(im, ref, 192) == 0);
    printf("secret: screen, chime, then status again - ok (%d beep commands)\n", g_ctBeepChanges - ctBeeps0);

    // a NETRICSA message
    st.unreadMessages = 1; DCVmu_SetStatus(&st); Frame(300);
    DCVmu_SetStatus(&st); Frame(50);   // the blip took the first frame
    Dump("NETRICSA message");
    for (int i = 0; i < 60; i++) { DCVmu_SetStatus(&st); Frame(50); }
    // after a load the counts start over without an event
    DCVmu_Loading(0.0f); Vblank(); Advance(2000); DCVmu_Loading(1.0f); Vblank(); Advance(1200);
    st.unreadMessages = 4; st.secrets = 5; DCVmu_SetStatus(&st); Frame(300);
    DCVmu_SetStatus(&st); Frame(300);
    assert(_iEvent == VMU_EVENT_NONE && _pbnTune == NULL);
    printf("message event; no event after a load - ok\n");

    // a boss fight, then a counted wave
    st.bossPercent = 73; DCVmu_SetStatus(&st); Frame(300);
    Dump("Boss fight (73%)");
    st.bossPercent = 40; st.bossCount = 12; DCVmu_SetStatus(&st); Frame(300);
    Dump("Counted wave (12 left)");
    // a Kamikaze still wins over the boss screen
    DCVmu_KamikazeNear(20.0f); DCVmu_SetStatus(&st); Frame(300);
    Shown(0, im); memset(ref, 0, 192); DrawBossScreen(ref, 40, 12);
    assert(memcmp(im, ref, 192) != 0);
    for (int i = 0; i < 20; i++) { DCVmu_SetStatus(&st); Frame(50); }
    st.bossPercent = -1; st.bossCount = -1;

    // Sam dies: tombstone + falling tune, kept while dead
    st.dead = 1; st.health = 0; DCVmu_SetStatus(&st); Frame(50);
    tones.clear();
    for (int i = 0; i < 30; i++) { DCVmu_SetStatus(&st); Frame(50); if (tones.empty() || tones.back() != g_aulBeep[0]) tones.push_back(g_aulBeep[0]); }
    Dump("Sam died (23 kills)");
    printf("death tune tones:"); for (uint32_t t : tones) printf(" %02x", (unsigned)(t & 0xff)); printf("\n");
    assert(tones.size() >= 4 && g_aulBeep[0] == 0);
    for (int i = 0; i < 40; i++) { DCVmu_SetStatus(&st); Frame(50); }
    Shown(0, im); memset(ref, 0, 192); DrawDeathScreen(ref, 23);
    assert(memcmp(im, ref, 192) == 0);
    // beeps off: events still show, no tunes
    st.dead = 0; st.health = 100; DCVmu_SetStatus(&st); Frame(300);
    dc_bVmuBeep = 0; st.secrets = 6; DCVmu_SetStatus(&st); Frame(300);
    for (int i = 0; i < 10; i++) { DCVmu_SetStatus(&st); Frame(50); assert(g_aulBeep[0] == 0); }
    assert(_iEvent == VMU_EVENT_SECRET);
    dc_bVmuBeep = 1;
    for (int i = 0; i < 60; i++) { DCVmu_SetStatus(&st); Frame(50); }
    printf("death screen and tune; beeps off still shows events - ok\n");
  }

  // --- pause screen: a game on, the player not drawn
  {
    st = Stat(85, 40, 120, 6); st.kills = 87; st.killsTotal = 142; st.secrets = 4; st.secretsTotal = 9;
    st.levelSeconds = 754;
    DCVmu_SetGameOn(1);
    DCVmu_SetLevelName("Sand Canyon");
    for (int i = 0; i < 4; i++) { DCVmu_SetStatus(&st); Frame(100); }
    Frame(800);   // paused: no more status
    Dump("Pause: Sand Canyon");
    DCVmu_SetLevelName("Valley of the Kings");
    DCVmu_SetStatus(&st); Frame(100); Frame(800);
    Dump("Pause: Valley of the Kings (start)");
    for (int i = 0; i < 6; i++) Frame(250);
    Dump("Pause: Valley of the Kings (scrolled)");
    st.levelSeconds = 3725; DCVmu_SetStatus(&st); Frame(100); Frame(800);
    unsigned char im[192]; Shown(0, im);
    // back in the game: status again
    DCVmu_SetStatus(&st); Frame(300);
    Shown(0, im); unsigned char ref[192]; memset(ref, 0, 192); DrawStatusScreen(ref, &st, 0);
    assert(memcmp(im, ref, 192) == 0);
    // main menu, no game: title
    DCVmu_SetGameOn(0); Frame(800);
    Shown(0, im); memset(ref, 0, 192); DrawTitleScreen(ref);
    assert(memcmp(im, ref, 192) == 0);
    printf("pause screen; status when playing; title with no game - ok\n");
  }

  // --- save files: icons, description, checksum
  {
    char str[40];
    LevelNameFromFile(str, sizeof(str), "Levels/02_SandCanyon.wld"); printf("  %s\n", str); assert(!strcmp(str, "Sand Canyon"));
    LevelNameFromFile(str, sizeof(str), "Levels/04_ValleyOfTheKings.wld"); printf("  %s\n", str); assert(!strcmp(str, "Valley of the Kings"));
    LevelNameFromFile(str, sizeof(str), "Levels/15_TheGreatPyramid.wld"); printf("  %s\n", str); assert(!strcmp(str, "The Great Pyramid"));
    LevelNameFromFile(str, sizeof(str), "Levels/TestLevel.wld"); assert(!strcmp(str, "Test Level"));
    DCCheckpoint cp2; memset(&cp2, 0, sizeof(cp2));
    strcpy(cp2.level, "Levels/04_ValleyOfTheKings.wld"); cp2.difficulty = 1;   // GD_NORMAL
    DCCheckpoint_Store(&cp2);
    for (int i = 0; i < 3; i++) Frame(50);
    const std::vector<unsigned char> &f = g_vFile;
    const int ctIcons = f[0x40] | (f[0x41] << 8);
    char desc[33]; memcpy(desc, &f[0x10], 32); desc[32] = 0;
    printf("  checkpoint: %d B (%d blocks), %d icon frames, speed %d, \"%s\"\n", (int)f.size(),
           ((int)f.size() + 511) / 512, ctIcons, f[0x42] | (f[0x43] << 8), desc);
    assert(ctIcons == 3 && !strncmp(desc, "Valley of the Kings - Normal    ", 32));
    std::vector<unsigned char> g = f; const unsigned crc = g[0x46] | (g[0x47] << 8); g[0x46] = g[0x47] = 0;
    assert(VmsCrc(g.data(), (int)g.size()) == crc);
    // and it reads back
    DCCheckpoint cpRead;
    g_bReadBack = 1;
    assert(DCCheckpoint_Load(&cpRead) && !strcmp(cpRead.level, cp2.level));
    g_bReadBack = 0;
    printf("save file: 3 icon frames, level description, checksum, reads back - ok\n");
    // the icons, for the preview
    FILE *pf = fopen("icons.bin", "wb");
    unsigned char pal[32], icon[512];
    IconPalette(pal, VMU_ICON_CHECKPOINT); fwrite(pal, 1, 32, pf);
    for (int i = 0; i < 3; i++) { DrawIconFrame(icon, VMU_ICON_CHECKPOINT, i); fwrite(icon, 1, 512, pf); }
    IconPalette(pal, VMU_ICON_SETTINGS); fwrite(pal, 1, 32, pf);
    DrawIconFrame(icon, VMU_ICON_SETTINGS, 0); fwrite(icon, 1, 512, pf);
    fclose(pf);
  }

  // --- writes behind the game ("vmuwritesbehind")
  {
    dc_iVmuScreen = DC_VMU_SCREEN_STATUS;
    dc_bOptVmuWritesBehind = 1;
    DCVmuStatus st2 = Stat(100, 0, 50, 2);
    DCVmu_SetStatus(&st2); Frame(300); Vblank(); Frame(16);
    DCCheckpoint cp3; memset(&cp3, 0, sizeof(cp3));
    strcpy(cp3.level, "Levels/12_Karnak.wld"); cp3.difficulty = 1;
    int w0 = g_ctFileWrites;
    DCCheckpoint_Store(&cp3);
    Frame(16);                                  // thread made, nothing written yet
    assert(g_ctThreads == 1 && !g_thd.bRan && g_ctFileWrites == w0 && _bVmuFileBusy);
    assert(!_bCheckpointWritten || memcmp(&_cpWritten, &cp3, sizeof(cp3)) != 0);
    int q0 = g_ctQueued;
    for (int i = 0; i < 5; i++) { st2.health = 90 - i; DCVmu_SetStatus(&st2); Frame(100); }
    assert(g_ctQueued == q0);                   // screens wait while it writes
    printf("behind: game frames go on while the checkpoint writes, screens wait - ok\n");
    RunWriter();                                // the write ends
    assert(g_ctFileWrites == w0 + 1);
    DCVmu_SetStatus(&st2); Frame(16);           // picked up, screens again
    assert(!_bVmuFileBusy && _bCheckpointWritten && !memcmp(&_cpWritten, &cp3, sizeof(cp3)));
    Vblank(); DCVmu_SetStatus(&st2); Frame(16);
    assert(g_ctQueued > q0);
    DCCheckpoint_Store(&cp3); Frame(16);        // same checkpoint again: not rewritten
    assert(g_ctFileWrites == w0 + 1 && !_bVmuFileBusy);
    printf("behind: checkpoint recorded when done, screens resume, no rewrite - ok\n");

    // settings: built at the call, written later; the same settings again: nothing
    _bSettingsKnown = 0;
    int w1 = g_ctFileWrites;
    DCVmu_SaveSettings();
    assert(g_ctFileWrites == w1 && _jobSettings.iKind == JOB_SETTINGS);
    Vblank(); Frame(16); RunWriter(); Frame(16);
    assert(g_ctFileWrites == w1 + 1 && _bSettingsKnown && _jobSettings.iKind == JOB_NONE);
    DCVmu_SaveSettings(); Vblank(); Frame(16); RunWriter(); Frame(16);
    assert(g_ctFileWrites == w1 + 1);
    printf("behind: settings queued, written, unchanged settings skipped - ok\n");

    // both queued, then quitting: checkpoint first, then settings, all waited for
    _bSettingsKnown = 0;
    cp3.difficulty = 2; DCCheckpoint_Store(&cp3);
    DCVmu_SaveSettings();
    int w2 = g_ctFileWrites;
    Vblank();
    DCVmu_FinishWrites();
    assert(g_ctFileWrites == w2 + 2 && !_bVmuFileBusy && !_bCheckpointDirty);
    assert(_jobSettings.iKind == JOB_NONE && _jobRunning.iKind == JOB_NONE && _bSettingsKnown);
    assert(!memcmp(g_vFile.data() + 0x30, "SERIOUSSAMDC", 12) && _cpWritten.difficulty == 2);
    printf("behind: quitting waits for checkpoint and settings - ok\n");

    // a read while a write is going waits for it, and reads what was written
    cp3.difficulty = 3; DCCheckpoint_Store(&cp3); Vblank(); Frame(16);
    assert(_bVmuFileBusy && !g_thd.bRan);
    g_bReadBack = 1;
    DCCheckpoint cpRead2;
    assert(DCCheckpoint_Load(&cpRead2) && cpRead2.difficulty == 3 && !_bVmuFileBusy);
    g_bReadBack = 0;
    printf("behind: reading waits for the write in progress - ok\n");

    // no thread to be had: written on the spot, as before
    g_bNoThreads = 1;
    int w3 = g_ctFileWrites;
    cp3.difficulty = 0; DCCheckpoint_Store(&cp3); Vblank(); Frame(16);
    assert(g_ctFileWrites == w3 + 1);
    Frame(16);
    assert(!_bVmuFileBusy && _cpWritten.difficulty == 0);
    g_bNoThreads = 0;
    printf("behind: no thread, written at once - ok\n");
    dc_bOptVmuWritesBehind = 0;
  }

  // frame rate screen
  dc_iVmuScreen = DC_VMU_SCREEN_FPS;
  for (int i = 0; i < 40; i++) Frame(1000 / 7);
  Dump("Frame rate (7 fps)");
  for (int i = 0; i < 80; i++) Frame(1000 / 24);
  Dump("Frame rate (24 fps)");

  // off
  dc_iVmuScreen = DC_VMU_SCREEN_OFF;
  Frame(300); Shown(0, img);
  for (int k = 0; k < 192; k++) assert(img[k] == 0);
  q = g_ctQueued;
  DCVmu_Loading(0.5f); Vblank();
  assert(g_ctQueued == q);
  printf("off: blank, no loading bar - ok\n");

  // TSE title check is compile-time; done
  fclose(g_fOut);
  printf("ALL OK\n");
  return 0;
}
