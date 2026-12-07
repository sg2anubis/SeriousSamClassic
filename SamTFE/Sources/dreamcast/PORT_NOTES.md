# Serious Sam TFE Dreamcast port: status notes

Hand-over notes so a new chat can pick up where the last one stopped.
Branch: `dreamcast` on https://github.com/sg2anubis/SeriousSamClassic

## Setup
- DreamSDK R4, KOS v2.2.2, GLdc 1.1.1. VS Code tasks: DC: Configure, DC: Build, DC: Make disc.
- Tested in Flycast with the serial console.
- Game data: D:\DCprojects\SSData (Steam .gro files plus the Levels folder).
- addr2line, from `/d/DCprojects/SeriousSamClassic/SamTFE/Sources/dreamcast` in the DreamSDK shell:
  `sh-elf-addr2line -f -C -e build/serioussam.elf <addresses>`
- DCOPTS.TXT in the data folder holds runtime switches (`nosound`, `nocddma`,
  `verbose`, `nosky`).

## Where it stands (2026-11-29, late)
- 32 MB console, build 71f48ea: Technology Test plays, the pad works
  (look and fire tested), 12-20 fps. Program image 3774 KB (-Os saved 154 KB).
- Texture shrink-on-read works (the 341-1365 KB temporary buffers are gone).
- Player body models only shrank ~100 KB each: 278-310 animation frames x 274
  vertices stay the same; dropping detail levels didn't remove vertices.
- RAM went from 2.2 MB over 16 MB at spawn to 5.3 MB over after playing a
  while: something grows during play. Next build prints
  "SSDC: memory: in use / free inside heap / high-water / lightmap cache"
  every 10 s to find out what.
- Crashed in glReadPixels (GLdc doesn't have it; used by lens flares and
  screenshots). Now stubbed in DCGLBridge.c, lens flares off in Dreamcast.ini.
- 2026-11-30 run (32 MB, 0b4a46e+): no crash, pad buttons reach the engine
  (Y = Button 3 forward, RT = 17 fire, Start = 4), soft reset works.
  Stick was far too twitchy: now a squared response curve and lower
  sensitivity (turn 62, look 58, dead zone 10).
- Memory during play: ~16.8 MB of heap in use (+3.8 MB program) = ~4.5 MB
  over 16 MB; ~1.8 MB more is free-but-fragmented (high-water 6 MB over).
  Big jump (+1.6 MB in use, +1.8 MB holes) at the first frames of play:
  rendering buffers (GLdc vertex lists?) - to investigate. Lightmap cache
  reached 834 KB: shd_fCacheSize cut from 2 to 0.5 MB. Memory line now
  also prints "sounds ... KB" (sample data in main RAM).
- Sound was 1.5-2 s late: the mixer kept the whole 64 KB ring buffer full
  (1.5 s at 11 kHz) plus 0.37 s in the AICA stream. Now queues only one
  mix-ahead + one request, and the AICA stream buffer is halved (~0.6 s max).
- Things "popped in" while walking: the engine's texture/lightmap probing
  (low-res placeholders until uploaded). Off in Dreamcast.ini
  (gfx_tmProbeDecay = 0).
- Hatshepsut (New Game) has not been retried since the model memory fixes.

## Pad layout (Controls/Dreamcast.ctl)
Stick: turn and look. Y forward, A back, X strafe left, B strafe right.
R trigger fire, L trigger jump. D-pad up/down next/previous weapon,
left duck, right use. Engine button names start at 0: A=0 B=1 X=2 Y=3
Start=4 Up=5 Down=6 Left=7 Right=8, L trigger=16, R trigger=17.

## Fixes so far
- Memory streams allocated 128 MB each up front (fine with virtual memory,
  fatal on the Dreamcast): they now start at 4 KB and grow (Stream.cpp).
- GLdc scissor clipping overwrote primitives: scissor skipping plus
  per-primitive draws (DCGLBridge.c).
- GLdc glBindTexture on an unknown name left the unit NULL: EnsureTextureExists.
- Sound mixer overflowed its buffer (heap corruption): clamp in
  PrepareSoundBuffer_SDLaudio (SoundLibrary.cpp).
- Video memory: Scripts/GLSettings/Dreamcast.ini (64 px textures, small
  shadows, no reflections or specular). GLSettings.lst matches "*PowerVR2*"
  (the files use CRLF line endings).
- Main RAM:
  - memory streams grow on demand instead of reserving 128 MB each (Stream.cpp);
  - big .gro entries are read through a 32 KB window (Stream.cpp);
  - animated models load straight into 8-bit vertices (Model.cpp);
  - models skip leading mip levels over 600 polygons, except weapons
    (Model.cpp, DC_MAX_MODEL_POLYGONS).
- Debug tools:
  - watchdog thread and stack painting (SeriousSam.cpp);
  - crash handlers (DCPosix.cpp);
  - heap guard (DCMemGuard.cpp, -DDC_HEAPGUARD=ON, off by default);
  - load-progress RAM/VRAM log (ProgressHook.cpp);
  - per-model memory log.

- Serial log written by a background thread (Engine/Base/Dreamcast/DCLog.c):
  KOS's serial driver busy-waits (~0.09 ms a character), so every log line
  used to stall the game for milliseconds. Text now goes into a 32 KB ring
  and a low-priority thread sends it while the game waits. Lines with "***"
  or an assert switch back to direct writes (crash output never lost); the
  watchdog's lines go out at once with everything queued before them.

- GLdc has a fixed table of 1087 texture names (MAX_TEXTURE_COUNT 1088 in
  its config.h) and asserts in glGenTextures when they run out ("txr" at
  texture.c:781). Hatshepsut hit it right after the intro cutscene. Serious
  Engine takes a name per texture, per animation frame, per probe texture and
  per cached lightmap. Now: no probe textures on Dreamcast; the bridge counts
  live names (memory line: "GL textures N of 1087"); when fewer than 96 are
  left, the oldest cached lightmaps give theirs back; and near the very end
  new names are refused (the texture draws plain) instead of crashing. The
  real fix for big levels is building libGL with a bigger MAX_TEXTURE_COUNT.

- Game time froze below 10 fps (status line "game speed 0%"): the
  single-threaded timer ran the network loop once per frame, so at most one
  game tick a frame (half speed at 10 fps), and below 10 fps the server's
  keep-up check failed every frame. Timer.cpp now runs one handler pass per
  elapsed tick (max 5 a frame); Server.cpp allows 6 ticks of lag.

- Sounds on the AICA's hardware channels (option DC_HW_SOUND, on by default;
  Engine/Sound/Dreamcast/DCAicaSound.c, DCVoices.cpp). Each sound is encoded
  to 4-bit Yamaha ADPCM when it loads (mono; anything over 65534 samples is
  resampled lower to fit one channel) and stored in sound RAM; the 16-bit copy
  in main RAM is freed (Hatshepsut: ~3.8 MB). The software mixer and the
  snd_stream are not used: each tick DCVoices gives playing sounds one of 48
  channels (steals the quietest one-shot when full; sounds out of earshot get
  none) and sends volume/pan/pitch changes. Fixes the crackling at low frame
  rates (the stream ran dry between slow frames). Not done: phase shift,
  the underwater bass filter, stereo sounds stay mono, music (mp3/ogg) still
  has no decoder. Log: "SSDC: sound: N of 48 channels playing ... sound RAM".

- Quieter serial log by default: the per-file, per-allocation, per-model,
  controls and pad lines only with "verbose" in DCOPTS.TXT; loading steps
  every 25% instead of 5%.

## Where to pick up (2026-12-01)

- Hatshepsut plays on the 32 MB console: intro, cutscene skip, fighting.
  Game speed ~100% (timer fix), 4-8 fps. Sound on the AICA works.
- Memory: ~20.8 MB heap in use, ~10-11 MB over a stock 16 MB at the peak.
- Speed: per frame ~110-250 ms is "draw" (CPU); GLdc draw calls are
  10-30 ms of it normally, 70-110 ms in big views with 500-700 draw calls.
- Engine profile (log 480ed9b8, Hatshepsut, ms per frame):
  "adding initial sectors"/AddZoningSectors() 67-70 (biggest single cost),
  ScanEdges 21-25 (PassPortal 9-13), RenderModels 13-18, RenderScene 12-15,
  AddSector ~12, AddEntitiesInSector ~8, RenderParticles 5-7.
  View_RenderModel and SwapBuffers numbers there are bogus (unbalanced timers).
- Code read so far: AddInitialSectors (Render.cpp) -> for a viewer entity,
  AddZoningSectorsAroundEntity (RenderAdding.cpp) walks the viewer's own
  sectors plus portal neighbours that pass a BSP sphere test; cheap by itself.
  But the timer also covers AddActiveSector of those sectors (vertex/plane
  transform, clipping, edges, AddEntitiesInSector) and the sky (background
  viewer). Other suspects: shadow-map rendering (re_bRenderingShadows, no
  viewer -> AddZoningSectorsAroundBox loops over EVERY entity and runs
  PrepareBrush on every brush), AddAllEntities fallback when no sector found,
  extra renders per frame (mirrors, sky).
- Added a breakdown (DC_PROFILE only): the log line "SSDC: initial sectors per
  frame: N calls (N for shadows), view / shadows / box search / add-all / sky
  ms, sectors added per call, max".
- Result (f6c854e, Hatshepsut, 2026-11-30 log): THE SKY. view 64-75 ms per
  frame, of which sky 61.7-62.1 ms - constant, wherever the camera looks.
  Shadows, box search and add-all are all 0. ~60 initial sectors per call
  (max 63, 116-119 in some spots). Sky = one AddZoningSectorsAroundEntity
  call for the background viewer (Render.cpp, end of AddInitialSectors).
  The engine's own AddSector (~12 ms), PrepareBrush (~2) and
  AddEntitiesInSector (~8) timers cover ALL sectors, so most of the sky's
  62 ms is somewhere else in that call - not yet known where.
- Next build (2026-11-30, late) to find out:
  - log line "SSDC: sky per frame: viewer in N sectors, N sectors added
    (polygons, portals, sphere tests, entities); add sectors / entities /
    portal scan ms" - timers inside the sky call only;
  - "nosky" in DCOPTS.TXT turns the background world off (background colour
    shows instead) - shows the frame rate without it.
  Test: one run as normal, one with nosky, same spot in Hatshepsut ~30 s
  each; send the end of each log.
- Result (08f71ec, 2026-12-01 log): sky = 1 sector, 30 polygons, 25 portals,
  but 3825 BSP sphere tests per frame = 61 ms "portal scan". Each sky portal
  relates to ~150 other-side sectors, and every inactive one got a
  CBspTree::TestSphere in DOUBLES (software-emulated on SH4, ~16 us each).
- Fix (2026-12-01): AddZoningSectorsAroundEntity rejects a related sector
  first with its absolute bounding box (bsc_boxBoundingBox.TouchesSphere, the
  same pre-test FindEntitiesInSector uses); only sectors the view sphere
  touches get the BSP test. Exact - a sphere outside the box can't be in the
  sector.
- Result (fd014d7, 2026-12-01 standing-still log): NO change, still 3825
  tests, 62 ms. So the related sectors' boxes all contain the sky viewer.
  3825 = 25 portals x 153: the same ~153 sectors are reached through every
  portal and tested again each time (a failed sector isn't marked).
- Fix 2: CBrushSector::bsc_ulDCSphereStamp (Brush.h, Dreamcast only) - a
  sector that fails is stamped with the call's number and skipped for the
  other portals. Exact.
- Result (a10701f, 2026-12-01, Flycast): WORKS. Sky 62 -> 2.3 ms, sphere
  tests 3825 -> 1, "adding initial sectors" 74 -> 13.7 ms. Same spot at the
  start of Hatshepsut: 210 ms / 4.7 fps -> 140 ms / 7 fps. Sky looks right.
- Next, per frame in that spot (580 draw calls): ScanEdges 25 (PassPortal
  13), RenderScene 25, rain particles ~20, AddSector 18, AddEntitiesInSector
  14, models 15, AddNonZoningBrush 10, GLdc draw calls 23, game 13.
  Note: KOS 2.2 builds with -m4-single (64-bit doubles in hardware, with FPU
  mode switches), so doubles are slower but not the whole story; the sky
  bug was mostly repeated work.
- Round 2 (2026-12-01, untested):
  - AddNonZoningBrush: invisible brushes (all polygons BPOF_INVISIBLE, e.g.
    clip/trigger brushes) are never added, so their full polygon scan ran
    again for every visible sector they touch, every frame. Answer cached in
    br_ulFlags (BRF_DCINVISCHECKED/BRF_DCALLINVISIBLE, Brush.h). Exact.
  - Rain (Entities/Common/Particles.cpp): 22x22 drops at 1.75 m instead of
    32x32 at 1.25 m - same area, ~480 lines instead of ~1024.
  Test: opening spot of Hatshepsut, standing still; compare
  AddNonZoningBrush (~10 ms) and RenderParticles (~20 ms).
- Result (b25bb73, 2026-12-01): no change - AddNonZoningBrush 9.8 ms,
  RenderParticles 18.5 ms in the same spot. AddNonZoningBrush's timer also
  covers AddActiveSector of the visible non-zoning brushes (real geometry
  work, not the invisible scan). The particle cost isn't (only) the rain.
- Added (DC_PROFILE): "SSDC: particles per frame: N drawn; by class (ms,
  entities, particles): ..." - RenderParticles time per entity class, top 6.
- Result (4f82d01): opening spot, RenderParticles ~20 ms = Weapon Item
  8.8 ms (2 items, 384 particles - Particles_Atomic, 2 sin/cos per particle)
  + Lightning 5-8 ms (17 entities, 250-390 lines). ~20 us per particle.
  No rain drawn in that spot (Player 0 particles).
- Fix (untested): Particles.cpp maps sin/cos to KOS fsin/fcos (fsca) on
  Dreamcast. If Lightning stays slow, it's the per-entity Particle_Flush
  (one GL draw call with clipping each); could batch or cap.
- Result (a1ad60a): WORKS. Weapon Item 8.8 -> 1.0 ms for the same 384
  particles. Opening spot ~137 -> ~131 ms (7.5 fps). Lightning is now the top
  particle cost: 6-10 ms, 17 entities, 300-500 lines (~20 us per line).
- Lightning (untested): RenderOneLightningBranch uses 5 knees per branch on
  Dreamcast instead of 10 (about half the lines). User OK with visual cuts
  that save time ("it won't be one to one").
- GLdc in cutscenes (untested fix): cutscenes draw the 3D view letterboxed,
  so the scissor rect is smaller than the screen. GLdc (d32a07c, draw.c
  apply_exact_scissor_clip) then clips EVERY GL_TRIANGLES/GL_QUADS triangle
  in software, and our overwrite-bug workaround split draws per primitive:
  ~100 ms of GLdc per cutscene frame vs ~23 ms in gameplay. Fix in
  DCGLBridge.c: for big rects (>=320x200) each primitive goes as a
  GL_TRIANGLE_STRIP (GLdc doesn't software-clip strips), and the rect is
  shrunk to whole 32-px PowerVR tiles so the hardware tile clip alone keeps
  the bars clean (60 px bars become 64). Small rects (menu text) unchanged.
  GLdc source for reading: github.com/Kazade/GLdc at d32a07c.
- Results (2026-12-01 late): lightning 6-10 -> 1-1.7 ms. Cutscene scissor
  fix (5925a0d): flyover frames with ~690 draw calls GLdc 86-89 -> 38-40 ms,
  whole frame 185-199 -> 138-146 ms; cutscene 5-8 fps -> 7-10 fps. Opening
  spot in gameplay 125 ms / 8 fps. Pause menu: 48 draw calls cost 21 ms of
  GLdc (small scissor rects -> per-primitive path for text) - could batch.
- Next big lead: GLdc draw-call cost varies a lot - opening spot 580 calls
  = 23 ms (40 us/call), flyover 660-700 calls = 88-108 ms (130-155 us/call).
  Find what makes those calls expensive (near-plane clipping of big
  polygons? texture binds, 680/frame? vertex counts?) - biggest remaining
  cost in busy views.
- After that the big ones (same log, busy views): RenderScene 25-68,
  RenderModels 10-40, RenderParticles 18-27, ScanEdges 18-26, AddSector
  12-18, AddEntitiesInSector 9-14, AddNonZoningBrush 5-10, GLdc draw calls
  20-100 ms with 400-700 draw calls. Doubles elsewhere (BSP, clipping) are
  worth grepping for the same reason.
- Then: streamed music (MP3 -> ADPCM at build time, streamed into sound RAM),
  then memory (animation compression, precache, GLdc buffers) for 16 MB.
- Ask for just the end of the log (from "Adding player") for speed tests.

## Research night (2026-12-01) - ideas to pick from, most promising first

Sources: GLdc source at the exact revision we run (github.com/Kazade/GLdc
d32a07c = "1.1-726-gd32a" in the boot log), the Katana R9/R10 docs and slides
(reference only, nothing copied), SH4ZAM tips page, the GTA3 Dreamcast port
interview (Software Engineering Daily #1825), KOS docs.

Speed
1. **Build GLdc ourselves (vendor it).** GLdc is BSD-2 (GPL-compatible).
   Owning it unlocks fixes we can't do through the bridge:
   - The engine's colour array is 4 x GL_UNSIGNED_BYTE (Gfx_wrapper_OpenGL.cpp
     pglColorPointer), and GLdc's fast vertex path (attributes.c
     _glIsVertexDataFastPathCompatible) only accepts 4 x GL_FLOAT colours. So
     EVERY engine vertex goes the slow generic path: 5 indirect reader calls
     per vertex plus half-float ST and packed-normal work even when those
     arrays are off. A ubyte-colour fast path is a small change in GLdc.
   - Scissor clip (draw.c apply_exact_scissor_clip): add a trivial-accept for
     triangles fully inside the rect; fix the in-place overwrite bug properly
     (then menus need no per-primitive split: pause menu = 21 ms of GLdc).
   - SceneListSubmit (platforms/sh4.c) does near-z clipping + perspective
     divide + store-queue writes for every vertex at swap time - most of our
     "swap/PowerVR" ~20 ms is this CPU work, not the PowerVR.
   Must build it with the same flags as DreamSDK's and keep d32a07c as base.
2. **Compiler flags.** Now -O2 -fno-omit-frame-pointer everywhere, no fast
   math. SH4ZAM's tips: -ffast-math -mfsca -mfsrra (sinf/cosf -> FSCA,
   1/sqrtf -> FSRRA; both need -ffast-math), -fomit-frame-pointer for
   release builds, -flto, -fipa-pta. Fast math can break code that relies on
   NaN/inf compares - try renderer/model/particle files first, drop it from
   any file that misbehaves. Keep frame pointers only in debug builds.
3. (ALREADY DONE in dreamcast/CMakeLists.txt: DC_ENGINE_OS = -Os for the
   engine with DC_HOT_SOURCES at -O2; entities -Os too.) **-Os for code size,
   -O2/-O3 only on hot files.** The GTA3/Vice City ports
   did this: within 1 fps of all -O3 while saving nearly 1 MB of code - that
   is RAM for us (.text is 2.35 MB). Hot files: Engine/Rendering/*,
   Engine/Brushes/*, Engine/Models/*, Engine/Graphics/DrawPort_*, Math.
4. **Sampling profiler** to find hot FUNCTIONS (the engine timers only cover
   what they bracket). dcprof (gitlab.com/simulant/dcprof) is a gprof-style
   sampler for KOS; or ours: the watchdog thread already reads the game
   thread's PC - sample it every 1 ms into a histogram, print the top 20 PCs
   every 20 s, resolve with sh-elf-addr2line. GTA3 used ~1000 samples/s at
   ~5% overhead.
5. **unsigned int -> float goes through double on the SH-4** (the int->float
   instruction only takes signed ints). Hot loops converting ULONG/UINDEX to
   FLOAT pay for a double conversion; cast through SLONG instead. Also use f
   suffixes on literals in hot code.
6. **pvr_get_stats()** (KOS): log vtx_buffer_used_max (GLdc's TA vertex
   buffer is 640 KB, PVR_VERTEX_BUF_SIZE in platforms/sh4.c; overflowing it
   freezes the picture on a real console - Flycast ignores it, see the Halo
   notes) and rnd_last_time (real PowerVR render time) in the timing line.
   Busiest frames now ~12k vertices x 32 B = ~400 KB, so watch it.
7. Turn DC_PROFILE off for final speed numbers (the timers cost time).

Memory (for the Codex branch too)
8. -Os (item 3) - probably the biggest single code-size win.
9. Fragmentation: the GTA3 port runs out of RAM after about an hour of play
   from fragmentation, not leaks. Log the largest free block next to "free
   inside heap" (walk newlib's free list, or KOS's allocator stats), and
   test long sessions on 16 MB.
10. Disc streaming: Sega's ADX docs plan for a GD-ROM seek of about 1 second
    and ~1 s of buffered sound per stream (44 kHz stereo ~50 KB/s). Any
    "load on first use" asset staging (Codex idea) or streamed music must
    buffer 1-2 s and read big contiguous chunks, files laid out in read
    order on the disc.

PowerVR facts (2DCHWOperation00.ppt) for later rendering work
- TA: independent polygons are inefficient, strips are good; many small
  polygons load the SH-4 bus, a few huge ones write many tile pointers.
- ISP ~15 clocks per polygon (~6.5 M polys/s), TSP one visible pixel per
  clock - the PowerVR is nowhere near our bottleneck; the CPU is.
- Translucent autosort slows with >100 overlapping layers (particles).
- Nice-to-have from GTA3: show free main/video/sound RAM on the VMU screen.

## Own GLdc build (2026-12-01 night, untested on the console)
- External/GLdc = GLdc d32a07c (BSD-2) built by dreamcast/CMakeLists.txt
  (option DC_OWN_GLDC, default ON; OFF links kos-ports' libGL again). Our
  changes are marked "Serious Sam Dreamcast port".
- Change 1: 4 x GL_UNSIGNED_BYTE colours accepted on the fast vertex path
  (attributes.c, draw.c generateElementsFastPath, draw_fastpath.inc).
- Checked on the PC: GLdc built with a stub backend, same quads / triangles
  / indexed draws through (a) new fast path with byte colours, (b) original
  GLdc's slow path with byte colours, (c) original fast path with float
  colours - all three submitted identical vertices.
- Expect: "GLdc draw calls" ms in the timing line to drop (opening spot was
  ~23 ms for 580 calls). If the build fails or something looks wrong,
  -DDC_OWN_GLDC=OFF gives the old behaviour.
- Next GLdc changes to consider: trivial-accept in apply_exact_scissor_clip,
  a cheaper SceneListSubmit, pvr_get_stats in the log.

## GLdc compact vertex lists (2026-12-02, untested on the console)
- Codex measured GLdc's frame lists at ~700 KB (opaque) + ~790 KB
  (translucent) with the player moving in Hatshepsut: every vertex is a
  64-byte Vertex (float colours, normal, ST, offset colour - unused here).
- DC_GLDC_COMPACT_VERTICES (default ON, needs DC_GLDC_SEGMENTED_LISTS):
  each draw is still generated/lit/clipped as 64-byte Vertex in a reused
  scratch buffer (draw.c DRAW_SCRATCH), then packSubmission() packs it into
  the list as 32-byte CompactVertex records = the PowerVR packed-colour
  textured vertex (flags, xyz, uv, ARGB8888, offset word holding w until
  submit; specular is never on so the PowerVR ignores it). Headers are 32
  bytes; the texture-stride meta rides in header words d3/d4 (always
  0xffffffff for packed-colour headers) and is restored before sending.
  platforms/sh4.c submit works on ListVertex (Vertex or CompactVertex),
  pushes 1 store-queue block per vertex instead of 2, and interpolates
  packed colours when clipping at the near plane.
- Checked on the PC: GLdc (stub backend) + the real sh4.c submit loop with
  the store queue redirected to a buffer; quads, triangles, strips, fans,
  indexed draws, untextured, translucent list, scissor (tile clip + sw clip),
  many vertices behind the near plane. Old vs new PowerVR streams: same
  2392 vertices and 6 headers, identical positions/UVs/colours; only the
  colour-format bits differ, and the stream is half the size.
- Expect about half of the lists' RAM back (~750 KB in that replay) and less
  CPU time in swap/PowerVR. The scratch buffer keeps the largest single draw
  (64 B per vertex) between frames.
- Off switch: -DDC_GLDC_COMPACT_VERTICES=OFF.
- Codex's result (2026-12-02, Flycast): with compact lists, 16 MB Hatshepsut
  loads, closes NETRICSA, moves through the opening area and runs past 120 s
  with the heap peak ~284-308 KB below the stock ceiling (lists 576 KB vs
  960-1,208 KB). 469 vs 480 frames in 45 s (noise or ~2% packing cost).
- Those runs used LTO and a 64 KB game stack. Both are now the defaults
  (DC_LTO ON, DC_GAME_STACK_KIB 64 - an old cached 128 is moved to 64);
  without them the program is ~400 KB bigger and 16 MB would not fit.

## VMU saves (2026-12-03, branch `dreamcast-vmu`, untested on Dreamcast)
- KOS's RAM disk has no directories (fs_ramdisk.c: mkdir is NULL), so every
  user file in a folder silently failed to write: settings, player profile,
  controls and saves were never kept, even until power-off. User paths under
  /ram are now flattened ("Players/Player0.plr" -> "/ram/Players~Player0.plr")
  in Stream.cpp, and Directory.cpp lists them back.
- Full saves ("SaveGame/...") are deliberately NOT flattened, so they keep
  failing: the RAM disk is main RAM and a save is hundreds of KB, mid-level.
  Only player 0's profile and controls are written (8 x 5 KB controls was
  too much for Karnak's 44 KB of headroom), and the ~20 KB settings file is
  removed from the RAM disk once it is read or on the VMU.
- VMU files (Engine/Base/Dreamcast/DCVmu.cpp), valid VMS with an "SS" icon:
  SSAMTFE.CFG (~12 blocks) settings + Player0.plr + Controls0.ctl, zlib with a
  2 KB window (~24 KB RAM, not 256 KB). Restored at boot before the game
  reads them; saved when leaving Options or the player profile and after the
  controls menu, only if changed. SSAMTFE.SAV (2 blocks) is the level-start
  checkpoint: Player.es captures level, difficulty, health, armor, keys,
  weapons, ammo and game stats in WorldChange() and FirstInit(); the frame
  loop writes it. Single-player LOAD is CONTINUE on Dreamcast: it starts the
  saved level and FirstInit() applies the checkpoint.
- Not kept: mid-level progress, NETRICSA messages, level-start position other
  than the level's normal start. Custom Level on a campaign map also replaces
  the checkpoint.
- Host-tested (fake memory card + engine zlib): round trips, change
  detection, damaged files ignored, VMS CRC checked independently.

## Known noise
- After a crash, the automatic reboot often shows "Wrong signature",
  "Unhandled exception" or a snd_stream assertion. These are side effects; ignore them.

## Still to do
- Get the first frame of Technology Test on screen: find more RAM (biggest
  globals from serioussam.map; sounds into sound RAM; build-time model and
  texture conversion, see the DCA3 notes in chat 2026-11-29).
- Hatshepsut: enemy models (Headman, Eyeman) need to fit in memory.
- VMU saves (/ram has no directories), OGG music, controller bindings,
  performance, and removing the debug logging eventually.

## Memory ideas (from DCA3 and the Kamui manual, 2026-11-30)
- Sound RAM (2 MB, nearly empty): play sounds on AICA hardware voices instead
  of mixing in main RAM; 4-bit Yamaha ADPCM is 1/4 of 16-bit. Measure sound
  RAM use in main RAM first.
  AICA manual (AICA_E.pdf) facts for this:
  - 64 hardware voices; 16-bit, 8-bit or 4-bit Yamaha ADPCM; forward loops.
  - Per voice: volume (TL, DISDL), pan (DIPAN, 32 steps), pitch (OCT + FNS,
    ~1.7 cent steps). ADPCM voices can only be pitched up 1 octave.
  - LEA/LSA are 16-bit sample counts from the start address: one voice can
    play at most 65,535 samples (~5.9 s at 11,025 Hz). Longer sounds need
    splitting/streaming (KOS has an ADPCM long-stream mode, AICA_SM_ADPCM_LS).
  - The ADPCM encode/decode algorithm is fully documented (tables 1 and 2),
    so a build-time encoder is simple. Built-in DSP could do reverb later.
- Small VQ textures (Kamui manual 6.2.4): 64x64 = 1 KB code book + 1 KB index
  = 2 KB vs 8 KB as RGB565; 128x128 normal VQ = 2 KB + 4 KB = 6 KB vs 32 KB.
  Frees video RAM (not main RAM) - would let textures go back to 128 px.
  Lightmaps can't be VQ (rewritten at run time). Needs build-time conversion.
- Palette textures: only one shared 1024-entry palette for everything, so
  not practical for Serious Sam's textures.
- Vertex lists for the graphics chip live in main RAM (GLdc grows them as
  scenes get busier) - a candidate for the RAM growth during play.
- Animated models: store frames as differences, unpack only the frames being
  drawn (Player/Body ~350 KB each).

## Sega Software Creation Standards (scstandards.pdf) - rules worth following
- A = accept, B = cancel in menus; Start = pause in game ("Required").
  So in game B must not open the menu (DCEvents.cpp maps B to Escape).
- Soft reset: hold A+B+X+Y, press Start -> Dreamcast menu. Done (DCEvents.cpp).
- Disc lid open: allow soft reset; failed disc reads should show a message,
  not crash.
- VMU saves: one file, name only A-Z 0-9 _ . , allocate the largest size up
  front. Serious Engine saves the whole world state (far bigger than a VMU's
  ~100 KB), so VMU saves will need a much smaller save format.
- Options should include stereo/mono.

## Katana SDK R9 documentation (Documentation.zip, 2026-11-30)
32 PDF manuals + 41 training slide sets. Useful for us:
- Sound (Audio.pps, Sound - Hardware.pps, A64 - Programming.pps, Aud64.pdf,
  SndTools.pdf): Sega's own model was exactly our plan - short effects
  (< 64k samples, mono) in banks in sound RAM, ADPCM-compressed (4:1 from
  16-bit, "for memory savings only"), longer sounds streamed. Tip from the
  converter docs: low-pass filter at half the sample rate before ADPCM to
  cut compression noise.
- Music: GD-DA / Redbook CD audio tracks play from the disc through the sound
  chip with no main RAM and almost no CPU (Aud64 acCd*, GD_Mastering.pps).
  KOS has cdrom_cdda_play. Serious Sam's music (1_00_music.gro, currently
  off) could become CD audio tracks on the disc image.
- Memory: Shinobi's syMallocStat reports total free AND the largest free
  block - worth adding the largest block to our memory line to catch
  fragmentation.
- Code size: Metrowerks.pps mentions overlay generation (loading rarely used
  code on demand). The program image is 3.8 MB, so menu-only or editor-only
  code as overlays is a long-shot idea.
- Speed, for later (OptTechnique.pps, SH-4OptExmpl.pps, SH-CProgTech.pps):
  FSRRA (fast 1/sqrt), FSCA (fast sin/cos), FTRV/FIPR (matrix/vector),
  store queues, cache tips. Profile first.
- VMU.pdf / vmutalk.pps for saves later.

## Katana SDK R10 documentation (mostly the same as R9; new bits)
- 2DCHWOperation00.ppt (PowerVR): VQ textures draw at the same speed as
  normal textures (512-byte index and code book caches). Performance hints:
  use punch-through for colour-key (alpha-tested) textures instead of
  sorted translucency, use mipmaps, use strips, mix polygon sizes, don't clip
  in X/Y yourself. Relevant once we chase frame rate.
- GDWorkshop.pps / GD_Mastering.pps: CD audio tracks must each be their own
  track; the disc layout needs at least one CDDA track anyway.
- PALmodes.doc: 50 Hz / PAL display modes, for European consoles later.
- Kage.ppt (online), Middleware.ppt (CRI ADX/Sofdec, licensed), VM.ppt
  (VMU basics) - not needed now.


## Halo: Combat Evolved Dreamcast port (2026-11-30)

github.com/ZagTheWag-dev/halo-dreamcast - same toolchain as ours (DreamSDK,
KOS 2.2.2, Flycast + GDEMU). Its own code is **CC0** (public domain), so we
may copy from it. Notes are in its engine/port/dc/README.md. Useful parts:

- **Sound (engine/port/dc/src/dc_sound.c, tools/n64/sounds_dc.py):** what we
  planned. Sounds converted at build time to AICA 4-bit ADPCM, mono, 22 kHz;
  files over 65,535 samples resampled lower to fit one channel. Played on
  AICA channels 0-31 straight from sound RAM through KOS's driver
  (AICA_CMD_CHAN start/stop/update). Sound RAM (1.8 MB usable) is an LRU
  cache: the level's first sounds preloaded, the rest read from the disc by
  a thread (sector-aligned files, DMA) when first played. Voice stealing:
  lower priority, quieter, older.
- **Music:** stereo ADPCM streamed from disc, decoded on the SH-4 into two
  ring buffers in sound RAM that channels 62/63 loop over (44 KB/s read).
- **Serial log:** queued and written by a separate thread while the game
  sleeps. Printing straight to serial cost ~100 ms per stats dump - ours
  prints directly, which may cause hitches.
- **Frame pacing:** a vblank handler counts refreshes; each frame gets
  exactly two (steady 30 fps) instead of Sleep fighting pvr_wait_ready.
- **Real hardware:** the TA vertex buffer overflowing freezes the picture on
  a console (Flycast ignores it); they cap each frame's packets. The SH-4
  also faults on unaligned access; dc_exceptions.c emulates it and logs each
  place once.
- **Renderer:** straight PowerVR (no GLdc), one ftrv per vertex, strips,
  near-plane clipping only for strips that cross it. Their numbers in
  Flycast: level ~1 ms, models ~2 ms, PVR 7.5-10 ms per frame.
- **VRAM:** menu pictures VQ-compressed with KOS's pvrtex and streamed into
  VRAM when first drawn, least recently drawn evicted.
- **Gameplay:** dead enemies despawned to save CPU on skinned vertices.
- Heap: ~9 MB left of 16 MB in a Blood Gulch game (their maps are trimmed by
  the N64 port's converter first).

## Katana training slides on speed (Kamui2.pps, OptTechnique.pps)

- Keep the Tile Accelerator fed: prefetch + FTRV transform + store queues
  straight to the TA; ~30 cycles a vertex is the target (6 M vertices/s).
- Fewer render-state changes (start a new strip header only when the state
  changes); strips and small vertex formats to cut bus traffic.
- Translucent autosort slows down with a lot of overlap (particles); use
  punch-through instead of translucent for alpha-tested textures.
- Mip-maps and bilinear only; twiddled textures; avoid trilinear.
- SH-4: FSRRA (1/sqrt), FSCA (sin/cos), FTRV (4x4 matrix), FIPR (dot);
  keep hot loops under 8 KB of code; MOVCA.L for block writes.
- Our renderer has no multitexture (GLdc lacks TEXTURE_ENV_COMBINE), so every
  wall is drawn twice or more (texture, lightmap, detail, fog/haze passes,
  all blended) - the likely main cost in big open views.

## SH4DER-PVR (github.com/JiltedValkyrie/SH4DER-PVR, 2026-11-30)

Dreamcast effects library by the author of the closed Halo port: screen
post-effects, per-vertex lighting, particles, shadows. Its own licence needs
credit and forbids selling it as a standalone library; that extra condition
is not GPL-compatible, so don't copy its code into this GPL tree - use it as
reference, or ask the author. Its parts are MIT and fine to use:
SH4ZAM (Falco Girgis: FSRRA/FSCA/FTRV maths) and SH4ZAM-DCE (batch kernels
such as shz_dce_project_vertices). Useful for us:
- "Real hardware notes": zero-area triangles draw as bright lines on a
  console (Flycast draws nothing); an uncompiled polygon header (all zeros)
  ends the TA list early; misaligned 4-byte access stops the SH-4.
- SH4ZAM / SH4ZAM-DCE for the engine's matrix and vector maths.
- The fault catcher idea: a crash report drawn on screen (no serial needed).

- The Dreamcast visibility cache generation advances when an entity leaves a
  brush, field-brush, or terrain render type. Prediction copies in
  `Engine/Entities/EntityCopying.cpp` do not bump the generation. Revisit
  prediction-copy invalidation when networking starts.
