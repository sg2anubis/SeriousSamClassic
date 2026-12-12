# Serious Sam Classic: The First Encounter — Dreamcast port

A work-in-progress homebrew port of Serious Engine 1.10 (Serious Sam: The
First Encounter) to the Sega Dreamcast, built with KallistiOS and the GLdc
OpenGL library. Everything Dreamcast-specific lives in this folder and behind
`PLATFORM_DREAMCAST` in the engine; the Linux/Windows build in
`../CMakeLists.txt` is untouched.

**No game data is included.** You need your own copy of Serious Sam Classic:
The First Encounter (Steam or GOG "Classic" version, not HD).

## Status

It's playable, but slowly, and it needs more RAM than a stock Dreamcast has.

- **Works:** the menus, Technology Test and the first level (Hatshepsut):
  intro, cutscenes, combat, controller, and sound effects on the AICA sound
  chip.
- **Speed:** about 4-8 fps in Hatshepsut, 12-20 fps in Technology Test.
  Game time runs at full speed even when the frame rate is low.
- **Memory:** needs **32 MB of RAM** for now (a RAM-modded console, or an
  emulator set to 32 MB). Hatshepsut peaks around 10 MB over a stock 16 MB.
- **Tested mostly in Flycast** with the serial console.
- **Not done yet:** music, mid-level saves (the VMU keeps settings and the
  start of the last level), a decent frame rate.

[`PORT_NOTES.md`](PORT_NOTES.md) has the full, dated status, every fix so far
and what's being worked on next.

## Requirements

- [DreamSDK](https://www.dreamsdk.org/) R4 (KallistiOS 2.2.x, SH-4 GCC 13) or
  any KallistiOS 2.2 toolchain.
- The GLdc port: DreamSDK Manager → KallistiOS Ports → libGL, or
  `cd $KOS_PORTS/libGL && make install clean`.
- CMake 3.13+ and a host C++ compiler (`g++`), used once to build the Ecc
  entity compiler. Without one, build Ecc elsewhere and pass `-DECC=/path/to/ecc`.

## Building

From a DreamSDK / KallistiOS shell:

```sh
cd SamTFE/Sources/dreamcast
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$KOS_BASE/utils/cmake/dreamcast.toolchain.cmake
cmake --build build
```

This produces `build/serioussam.elf` (`--target dc_libs` builds only the
libraries).

Build options (`-DNAME=ON/OFF`):

| Option | Default | What it does |
|---|---|---|
| `DC_HW_SOUND` | ON | Sounds on the AICA's hardware channels from sound RAM |
| `DC_PROFILE` | ON | Engine profiling timers in the serial log |
| `DC_ENGINE_OS` | ON | Optimise engine and game code for size (hot paths stay -O2) |
| `DC_OWN_GLDC` | OFF | Build the vendored GLdc instead of linking the SDK library |
| `DC_GLDC_SEGMENTED_LISTS` | ON | Grow the vendored GLdc polygon lists in reusable blocks |
| `DC_GC_SECTIONS` | ON | Drop unused code and data at link time |
| `DC_HEAPGUARD` | OFF | Wrap malloc/free/new/delete with corruption checks |
| `DC_COMPACT_PROJECTION` | OFF | One-slot `CAnyProjection3D` (~440 B instead of 1,628 B). Same math, less memory; the renderer keeps one per brush in view. Logged as `build option compactprojection` on the second serial line, so put it in the disc record |

## Making a disc image

Put your game's `.gro` files and its `Levels` folder in one folder, then:

```sh
./make_disc.sh /d/DCprojects/SSData      # your data folder
```

This builds `build/serioussam.cdi` with the game as a scrambled
`1ST_READ.BIN`, your data and the small data folders from this repo. Load it
in Flycast or burn it to a CD-R. It needs `scramble`, `makeip`, `mkisofs` and
`cdi4dc`; DreamSDK ships them, and the script tells you if one is missing.

From a Windows terminal (PowerShell or Command Prompt), `make_disc.cmd` runs
the same script in DreamSDK's shell for you:

```text
.\SamTFE\Sources\dreamcast\make_disc.cmd                 # data from D:\DCprojects\SSData-campaign
.\SamTFE\Sources\dreamcast\make_disc.cmd -Name test3     # also copies test3.cdi/.elf to D:\DCprojects\disk\test3
.\SamTFE\Sources\dreamcast\make_disc.cmd -Nightly          # copies to D:\DCprojects\disk\SSTFEDC_nightly_b<number>
.\SamTFE\Sources\dreamcast\make_disc.cmd -Data D:\DCprojects\SSData
```

`-Name` keeps each disc with its `.elf` and a note of the commit, which is
what a crash screen needs. `-DreamSDK` and `-DiskDir` change the other folders.

### Profiling

Put `profile` in `DCOPTS.TXT` to find out where the frame time goes. A small
thread samples the game thread about 500 times a second, and every 30 seconds
the log gets how much of the time the game was running or waiting (for the
PowerVR, the disc, ...) and its busiest code addresses. Play the part you want
to measure for a minute or two, save the log, then name the addresses with the
`.elf` from the same build:

```
python SamTFE\Sources\dreamcast\profile_report.py SeriousSam.log D:\DCprojects\disk\SSTFEDC_nightly_b240\SSTFEDC_nightly_b240.elf
```

It prints the busiest functions with their share of the time, what the game
waited on and which part of the game called the wait (for slow loads), and `--each`
adds a table per 30-second window (one for loading, one for a fight...).
It also splits the running time by area of the engine: game logic (entity
thinking/AI, movement, collision), rendering (models, particles, shadows),
GLdc, sound and file reading. Those are "inclusive" times, a function plus
everything it calls, so they overlap. The switch costs about 32 KB of RAM and a percent or two of speed, so leave it
off on discs that aren't for measuring.

### Build numbers

Every build gets a number: the count of commits on the checked-out branch, so
it only goes up as work is merged. `BuildInfo.cmake` works it out on each
`cmake --build` (git must be on the PATH) and the game shows it:

- on the main menu, bottom corner: `1.10 DC b231 (2df13e6)`
- as the first line of the serial log: `SSDC: Serious Sam Dreamcast build 231 (2df13e6, dreamcast-merged, 2026-12-04)`

A `+` after the number (`b231+`) means the build had changes that weren't
committed, so it isn't exactly that commit. `-Nightly` names the disc folder
after the number and `-commit.txt` records it, so a crash photo with the
number on it can be matched to its `.elf`.

### Test switches (DCOPTS.TXT)

`DCOPTS.TXT` is read from the disc at startup. `make_disc` copies the one in
your data folder if there is one, otherwise `dreamcast/DCOPTS.TXT` from this
repository, which has the memory settings the stock 16 MB campaign was tested
with. Words can be on separate lines or together; `#` starts a comment. The
Dreamcast build also defaults to no entity precaching (`gam_iPrecachePolicy`
0), so `Game_startup.ini` needs no local edit:

| Word | Effect |
|---|---|
| `nosound` | Don't start the sound chip |
| `nocddma` | Never let the CD drive DMA straight into game buffers |
| `verbose` | Much more detail in the serial log |
| `nosky` | Don't draw the level's sky (for speed tests) |
| `showfps` | Show the frame rate in the corner during play |
| `showalllevels` | List every level in Custom Level, not only ones you've reached (test discs; not saved to the VMU) |
| `profile` | Every 30 s, log where the game spends its time (see "Profiling" below) |
| `profilephases` | Report elapsed gameplay and drawing phase timers alongside the frame budget |
| `profilemodeltotal` | Time delayed model rendering with only its enclosing phase probe |
| `profilemodelbudget` | Break down delayed model time, including texture updates and submissions |
| `packedbitmapblur` | Trial bit-identical packed-channel processing for the interior of the +4 bitmap filter |
| `logreads` | Log file opens, reads, and GD-ROM sector timings after the first gameplay frame |
| `nodiscsectors` | Use the original disc read sizes and buffering for comparison with whole-sector reads |
| `brushstrips` | Trial paired triangles in opaque brush batches with vendored compact GLdc |
| `directbrushes` | Trial direct PowerVR submission for eligible opaque brush strips with vendored compact GLdc |
| `reuseindexeddefaults` | Trial packing disabled indexed GLdc attributes once per draw |
| `fusemodelpack` | Trial packing diffuse model UVs and colors in one surface traversal |
| `batchscancounters` | Trial updating visibility edge-transition statistics once per scanline attempt |
| `inlinebrushbounds` | Trial inlined movement bounds checks for non-zoning brush polygons |
| `snapshotbrushbounds` | Trial keeping an independent copy of the movement bounds during the non-zoning brush scan |
| `inlinezoningbounds` | Trial inline contact checks with fixed movement bounds in zoning-sector scans |
| `reusebrushclip` | Trial: within one world clip, reuse the projections for a static brush across its sectors, and read the near polygons' sectors once instead of once per zoning sector (bit-identical results) |
| `clipsectorbox` | Trial: in collision, skip a static non-zoning brush sector whose bounding box misses the movement path (no projections, no polygon scan). Its box is the union of its polygons' boxes, so no polygon could have clipped: bit-identical results |
| `clipbrushbox` | Trial, use with `clipsectorbox`: test a static non-zoning brush's whole box before its sectors are listed for collision. The brush box is the union of its sector boxes, so a miss means none of them could clip: bit-identical results |
| `fastmarkerscan` | Trial: enemy path starts find the nearest navigation markers with a class-pointer test instead of a string compare, and find the source and destination markers in one pass. Same entities, same order, same comparison: identical picks |
| `visraycache` | Reuses a caster's previous brush visibility result within a tick when the ray, caster sectors, and geometry still match. Default off; `profilephases` reports hits and misses. |
| `reusegridqueries` | Trial reuse of ordered model collision candidates for repeated grid ranges with unchanged membership |
| `loadrefresh500` | Trial 500 ms loading redraw interval with immediate first and final updates |
| `nomodelpreload` | Load world-state models on first reference to measure model residency |
| `fullmodelvertices` | Disable animation vertex compaction for comparison |
| `crashtest` | 5 s after the first frame, crash on purpose to try the crash screen (`crashtest=halt` goes through `abort()`) |

`logreads` is off by default. Its read records show the requested and
returned bytes, file-system call duration, and time spent inside GD-ROM
sector calls, all measured before writing the log. An archive member
appears after its `.gro` path. The sector time is included in the
file-system duration and includes polling, transfer and scheduling.

### Per-level settings (`DCLEVELS.TXT`)

`DCOPTS.TXT` sets the memory cuts for the whole disc. `DCLEVELS.TXT` changes
them for single levels, so tight levels can cut more and roomy ones less.
`make_disc.sh` copies it from your data folder, or uses the repository's
[`DCLEVELS.TXT`](DCLEVELS.TXT) if your data folder has none. One line per level:

```text
12_Karnak         flatshadows weaponcachepressure
05_MoonMountains  precache=1 modelpreload lowrammodelmips=120
```

Settings: `lowrammodelmips=N` (0 = full models), `nomodelpreload` /
`modelpreload`, `precache=N` (0 none, 1 smart, 2 all), `flatshadows`, and
`weaponcachepressure` (reclaim inactive weapon assets near the heap limit). Anything
a line leaves out, and every level without a line, uses the disc-wide value.
The settings are applied each time a level loads, and the log shows them
(`SSDC: level settings`). The repository's file turns on flat shadows for
Valley of the Kings and Karnak. Tomb of Ramses and Karnak reclaim inactive
weapon assets under heap pressure. Tomb can need that space before its exit
camera when the Tommy Gun and minigun have both been equipped. The other
lines are commented-out suggestions to test first.

### Quit

On the Dreamcast, **Quit** saves any changed settings and a pending checkpoint
to the VMU, then goes back to the Dreamcast's system menu. It doesn't run the
PC shutdown, which crashed on the first console run. In Flycast this needs a
real BIOS; with Flycast's built-in BIOS it may just stop.

### Saving (VMU)

A Serious Engine save holds the whole level and is far bigger than a VMU, so
the Dreamcast port saves two small files on the first VMU it finds:

- `SSAMTFE.CFG` (about 12 blocks): settings, player profile, controls and
  the levels you have reached (the ones **Custom Level** lists). They come
  back at startup and are saved when you leave Options, when you quit, and
  the first time you reach a new level.
- `SSAMTFE.SAV` (4 blocks): the start of the last campaign level you reached,
  with your difficulty, health, armor, weapons, ammo and score.
  **Single Player → Continue** restarts that level with them, and so does
  pressing fire after you die.

Progress inside a level isn't kept after power-off. Details are in
[`PORT_NOTES.md`](PORT_NOTES.md).

### VMU screen

Every VMU plugged into a controller shows something:

- **In menus and cutscenes:** the title.
- **While a level loads:** a progress bar and percentage.
- **During play** (Options → Advanced Options → VMU options → VMU Screen):
  - *Health, armor, ammo* (default): health in big digits, armor and the
    current weapon's ammo under it. The heart blinks at 25 health or less.
  - *Frame rate.*
  - *Off.*

**Kamikaze warning:** when a screaming Beheaded Kamikaze is charging at you
from 50 m or closer, the screens flash "AAAH!" with its distance, and the
VMUs beep like a parking sensor: a beep every 0.8 s at 50 m, faster as it
closes in, nonstop within 6 m, switching between two pitches. It stops when
the Kamikaze is gone, and during level loads. Beeps can be turned off under
VMU options → VMU Beeps (the screen still warns). The Kamikaze reports its
distance each time it steers (`Entities/Headman.es`), so nothing scans the
level for it.

**Pause screen:** when a game is running but its player isn't being drawn
(paused, or the menu over the game), the screens show the level's name
(scrolling if it's long), kills, secrets and time in the level.

**Save icons:** the checkpoint (`SSAMTFE.SAV`, 4 blocks) has an animated
cannonball whose fuse sparks over three frames, and the description
"Valley of the Kings - Normal" in the Dreamcast's file manager. The settings
file (`SSAMTFE.CFG`) has a gear. The icons are drawn by code when a file is
written.

**Events** (on the health/armor/ammo setting):
- *Secret found:* "SECRET" and the count (3/7) with a rising three-note chime.
- *New NETRICSA message:* an envelope with two blips.
- *Sam dies:* a tombstone with the level's kills and a falling tune; it stays
  while he's dead.
- *Boss fight:* the boss's health bar (or, in a counted wave fight, how many
  enemies are left), as long as the game's own boss bar is up.

The player sends its state each frame and the VMU code spots the changes, so
nothing fires after a load or the menus. A Kamikaze warning beats all of
them. Tunes follow the VMU Beeps setting.

**VMU replacements (VMU Pro, VM2...):** each VMU is logged once when it is
plugged in (`SSDC: VMU: A1 is "Visual Memory" ...`) with the name, function
bits and per-function data it reports, which is how a newer device that
offers more than a 48x32 mono screen would show up. The disc's product
number is `T-SSAM1` (`make_disc.sh`), so devices that keep a memory card per
game can tell the port apart from other homebrew.

The settings are saved on the VMU with the other settings. The screens only
update when something changes, at most four times a second, and the game
doesn't wait for the VMU to answer (`vmu_draw_lcd()` would wait up to a
maple frame per VMU). A sent update is always answered by
KallistiOS's maple DMA handler (even from a VMU pulled out), so it is never
touched; VMU file access waits for it. Only an update never sent (maple
vblank handling stopped) is taken back after 500 ms. Late updates are
logged with the maple vblank/DMA counters. The code is in `Engine/Base/Dreamcast/DCVmu.cpp`; the
menu entry is `dreamcast/disc/Scripts/CustomOptions/VMU-Options.cfg`, which
`make_disc.sh` copies onto the disc.

### Crash screen

A console without a serial cable shows nothing when the game stops. So when
it does (out of memory, an assert, a CPU exception such as a bad address,
or no frame and no disc read for two minutes), the game turns the PowerVR
off and writes a report on the TV: what happened, code addresses from the
stack and the last eleven lines of the log, which include the loading stage
and the RAM left. Photograph it. Turn the addresses into function names with
`sh-elf-addr2line -f -C -e build/serioussam.elf <addresses>`; that needs the
`serioussam.elf` from the same build as the disc. The same report goes to
the serial port. The code is in `Engine/Base/Dreamcast/DCCrashScreen.c`.

### Hatshepsut model preload benchmark

Flycast, New Game on Normal, with sound, sky, and CD DMA enabled. A clean
`b25bb73` build in 16 MiB mode failed during model preload on a 10,972-byte
allocation for model texture vertices. The same disc in 32 MiB mode loaded
Hatshepsut and reached the opening cutscene. Its largest sampled heap break
through the test was `0x8d5f6000`, 6,168 KiB beyond the stock KallistiOS limit
of `0x8cff0000`.

The preload comparison used the same instrumented ELF in both 32 MiB runs,
with Flycast fast GD-ROM loading enabled for both. The only game option that
differed was `nomodelpreload`.

| Checkpoint | Eager model preload | First reference | Live heap saved |
|---|---:|---:|---:|
| After dictionary preload | 14,449,144 B | 7,941,272 B | 6,507,872 B |
| After entity state and dictionary release | 15,975,728 B | 15,975,352 B | 376 B |
| After entity precache | 17,932,264 B | 17,932,000 B | 264 B |

Both runs had 87 referenced models after entity loading and 121 after
precaching. Both reached a sampled heap break of `0x8d5f6000` within 30 seconds
of the opening cutscene. The route from the start of model preload to the cutscene
was about one second longer at 60 Hz with first-reference loading.
That mode reached past 50% of entity loading on 16 MiB before a 271,156-byte
allocation for 8-bit animation vertices failed. Eager preload remains the
default. Further reductions require reducing the resident cost of the models
or other data used by the level.

### Hatshepsut resident model memory

The 32 MiB vertex comparison used the same SH-4 executable with
`nomodelpreload` on both discs. The control also set `fullmodelvertices`.
Flycast fast GD-ROM loading was enabled for both. The route selected
New Game on Normal and let the cutscene play without input.

Vertex compaction retained the vertices referenced by the remaining mips,
polygons, texture vertices, and attachment points. Seven models dropped
1,291,504 bytes of frame data by the opening cutscene. Live heap savings
were 932,408 bytes after entity loading and 932,288 bytes after entity
precache. The sampled heap peak through the first 30 seconds of the cutscene
fell from `0x8d5f7000` to `0x8d49b000` (1,392 KiB). A second pass through
the selected frame data added about 33 seconds between the start of model
loading and the cutscene in this run. Both runs rendered into gameplay after
the intro.

With vertex compaction on 16 MiB, the game passed the previous 271,156-byte
animation vertex allocation failure. A later 32-byte polygon-vertex
allocation failed during entity loading at a heap break of `0x8cfef000`.

Sizing the mip record array to the model's declared count then reduced
`sizeof(CModelData)` from 5,332 to 1,756 bytes on SH-4 before the separately
allocated array. Compared with vertex compaction alone, live heap fell
276,656 bytes after entity loading and 388,304 bytes after precache. Together,
the two changes saved 1,320,592 live heap bytes at the precache checkpoint.
The combined peak through the first 30 seconds of the cutscene was
`0x8d43a000`, 1,780 KiB below the full-vertex control and 4,392 KiB above
the stock heap ceiling. Over 135 seconds from the first cutscene start,
including the transition into gameplay, the combined peak was 7,492 KiB
above the stock ceiling, 2,072 KiB below the matched control.
The combined 16 MiB run reached the 75% entity-loading checkpoint before
a 516-byte model preparation allocation failed. The 32 MiB run loaded
Hatshepsut and rendered the cutscene.

### Projection scratch, polygon pools, and link size

These Flycast runs selected Hatshepsut on Normal, with fast GD-ROM,
`nomodelpreload`, and the default entity precache policy. Each row compares
the change in isolation against the indicated parent configuration. Peak
heap break is measured through 180 seconds after the first cutscene begins.

| Change | Comparison | Live heap saved after entity state | Live heap saved after precache | Heap peak saved |
| --- | --- | ---: | ---: | ---: |
| Share the model projection workspace | Dynamic mip slots | 373,456 B | 515,472 B | 872 KiB |
| Pool polygon vertices by model mip | Shared projection workspace | 310,024 B | 384,008 B | 380 KiB |
| Link-time optimization | Shared projection workspace | 9,672 B | 9,672 B | 68 KiB |
| All three plus smaller GLdc reservations | Dynamic mip slots | 1,037,592 B | 1,253,544 B | 1,792 KiB |

The projection workspace is reused across model draws and polygon queries.
The polygon arena replaces thousands of short per-polygon allocations.
Both model changes preserve the indices and the on-disc format. Both
32 MiB runs reached the first cutscene after about 507 seconds at 60 Hz,
and continued rendering after the cutscene ended.

Set `smallgllists` in `DCOPTS.TXT` to try smaller initial GLdc lists.
Initial reservations fall from 480 to 144 KiB. The default capacities are
unchanged otherwise. During the later scene the tested lists grew to 1,152
KiB combined, compared with 1,248 KiB for the pooled-vertices run with
default lists. The SH-4 GCC link-time optimization experiment used
`-flto=4 -ffat-lto-objects` in both `CMAKE_C_FLAGS` and `CMAKE_CXX_FLAGS`.
It removed 339,636 bytes from text, data and BSS combined. This was a
local build option and the link emitted existing-code declaration and
one-definition-rule warnings. The 32 MiB run completed the same route.

With all changes enabled, the stock-RAM run passed the 75% entity-loading
checkpoint and failed when opening an archive entry for another asset.
The failed request was for a 32,768-byte zip read window, with a break at
`0x8cfea000`. In 32 MiB, entity-state loading finished at `0x8d09f000`
(700 KiB over stock) and the gameplay-route peak reached `0x8d670000`
(6,656 KiB over stock). The comparison uses `0x8cff0000` as the stock heap
ceiling, which leaves 64 KiB above it for the KallistiOS stack. The combined
image used 3,602,528 bytes of text, data and BSS. KallistiOS and the image
placed the start of the heap at roughly 3,582 KiB from the RAM base.

A separate 32 MiB diagnostic used the mip-slot executable and set the
entity precache policy to zero from the Flycast harness. This saved
1,844,960 live heap bytes at the end of precache. At 180 seconds after the
first cutscene begins, the high-water mark fell by 540 KiB because assets
loaded on demand during the route. Combined with the multi-megabyte gap
above, that result calls for measuring asset residency through gameplay
before deciding where to trim the remaining load.

### World loading on stock RAM

The checks below build on the combined model, LTO and small-GLdc variant.
Figures are successive differences in live heap in 32 MiB Flycast, using
the entity-state and entity-precache checkpoints from the serial log.

| Change | After entity state | After entity precache |
| --- | ---: | ---: |
| Omit unused array prefetch padding | 543,032 B | 564,408 B |
| Defer the display buffer for each effect texture | 448,192 B | 453,608 B |
| Pool projections for active brushes | 543,840 B | 543,856 B |
| Omit bump vectors on model mips where every vector is zero | 159,864 B | 180,624 B |

The `lazyeffectframes` option allowed stock-RAM Flycast to complete world
and entity loading for Hatshepsut for the first time in this series. It
left the effect-state and base-texture buffers in place. Regular textures
released their temporary CPU frame buffers on upload. The saved effect
display buffers totaled 447,824 bytes at the entity-state checkpoint.

The brush change moves projection storage from each brush to a renderer
pool used during scanning. The allocation trace identified a 559,108-byte
block of brush records for the first level. The model bump-vector change
preserves TXV2 serialization and all nonzero bump vectors. With both
changes, 16 MiB Flycast completed the entity-state checkpoint at
`0x8cf01000`, with 956 KiB below the stock heap ceiling. The same build
with default precache still failed later in precaching. A separate
no-precache 16 MiB diagnostic passed that checkpoint and hit a
91,760-byte allocation before the intro. The 32 MiB tests rendered
through the intro. One run also skipped the camera via the Dreamcast Use
button and replayed movement inputs. These checks were in Flycast.

The diagnostic `DC_ALLOC_TRACE` CMake option emits allocation and free
events in a guest RAM ring for Flycast. It adds 128 KiB of BSS and is off
in budget comparisons. `verbose` logs RAM used for texture pixels and
effect buffers. The allocation trace found roughly 78,000 live heap
blocks after entity-state load. Requested payload was 13,067,814 bytes
versus 13,728,544 bytes in use per `mallinfo` in that trace build. The
difference includes allocator overhead and alignment. After the opening
scene changes, GLdc list growth can briefly hold both the old and new
render buffers. A lower live heap at load does not guarantee a lower
gameplay heap break.

### Later 16 MiB load limits

The `smallglimmediate` option reduces GLdc's immediate-mode reservation
from 192 to 16 KiB. The three polygon-list options are independent of
this scratch allocation. In 32 MiB Flycast, startup and the entity-state
checkpoint each saved 176 KiB from the immediate-mode change.

The `streamaica` option reuses the original PCM conversion and Yamaha ADPCM
encoding while writing to AICA in 1 KiB blocks. Host comparison against the
original encoder produced identical sample counts, rates and ADPCM bytes
for 78 mono and stereo cases, including lengths above the AICA limit.
`wind.wav` passed its previous stock-RAM failure point. The log recorded
322,312 bytes of PCM processed with 1,088 bytes of streaming upload state.
The next default-precache failure was loading a large animated texture.

The stored-model media experiment repacked `.mdl` entries in an isolated
disc staging directory as stored ZIP members and checked the entry names,
sizes and CRCs. A stored entry uses a 16 KiB file window and no zlib decoder.
Deflated entries keep the 32 KiB window. Resident memory was effectively
unchanged. The test disc grew by about 19.4 MB, and its 32 MiB run reached
the entity-state checkpoint about 10 seconds later than the deflated
control with Flycast fast GD-ROM. This is a packaging experiment.

With the array, model and texture-effect changes, WAV streaming and
small GLdc reservations, a stock-RAM diagnostic with entity precache
disabled reached the first Hatshepsut cutscene camera. It then exhausted
the heap on a 2,048-byte allocation in the model rendering path. This was
a load milestone. The game had no remaining heap headroom for gameplay.

Set `lowrammodelmips` to test a lower detail limit for world models. The
option changes the leading-mip polygon limit from 600 to 220 and keeps
the existing player and weapon rules. It still selects the final mip if
none are below the limit. The 32 MiB comparison saved 1,471,568 live heap
bytes after entity state and the same amount after precache. At that
point 16 MiB Flycast also completed entity precache and started the first
Hatshepsut cutscene with the normal precache policy. Model geometry can
look coarser with this option. A separate stock-RAM run with precache
disabled skipped the intro and then exhausted RAM while GLdc was growing
the opaque polygon list for the gameplay view.

For eligible RGB animations with a colored first frame, `streamtexframes`
uses the normal texture conversion and upload settings with one CPU pixel
buffer. The grenade and particle explosion textures each had 23 frames.
Each now stages 21,844 bytes of pixels at a time instead of 502,412 bytes,
saving 480,568 bytes during its load. The 32 MiB run retained essentially
the same live heap after precache. The stock run with the 220-polygon
model profile played the first 106 seconds of the opening cameras before
the next scene failed growing renderer scratch.

On the Dreamcast, the brush projection pool now resets its used count
each frame and keeps the allocated blocks. The previous consolidation
tried to replace six small blocks with one 156,288-byte block while
cleaning up a busy view. Retaining the blocks eliminated that request.
The same change does not bound the rest of the renderer's working set.

The optional build setting `DC_GAME_STACK_KIB=64` saved 64 KiB from the
game thread's reservation. The default is 128 KiB. The stack paint was
sampled across startup, loading and the 32 MiB scripted route. The
largest observed use so far was 19,280 bytes. This test covers Hatshepsut.

`lowrammodelmips=120` is the more aggressive test of the same model
policy. It saved a further 593,856 live bytes after entity state and
695,016 bytes after precache compared with the 220-polygon profile in
the 64 KiB stack build. This test lowers model detail further. The
weapon and player limits are the same in both profiles.

Two GLdc growth experiments retained the same geometry. Reserving 256 KiB
for each of the opaque and translucent lists at startup added 384 KiB of
resident RAM and made the 16 MiB camera-skip route fail earlier. A local
realloc-backed version of GLdc's aligned vectors increased the matched
32 MiB heap peak by 208 KiB in the 220-polygon tests. The branch uses the
SDK GLdc for these builds. The original allocation behavior is documented
in [GLdc's aligned-vector source](https://gitlab.com/simulant/GLdc/-/raw/master/containers/aligned_vector.c).

With normal entity precache and the 120-polygon profile, the 16 MiB
Flycast run finished loading Hatshepsut and exited both opening cameras
using the regular controller action. The first movement sequence failed
while GLdc was growing its opaque polygon list. The 118,784-byte heap
extension would have ended at 0x8cff8000, 32 KiB above the stock
KallistiOS heap ceiling. The matched 32 MiB control completed the brief
movement sequence and peaked 1,600 KiB above that ceiling. Live heap
after precache was 11,201,800 bytes in both runs.

Testing the existing shadow cache settings at 128 KiB and a 0.1-second
flush delay lowered the settled 32 MiB lightmap cache from 432 to
125 KiB. The total live heap fell about 315 KiB. The 32 MiB peak remained
1,600 KiB over the stock ceiling, and the 16 MiB run still exhausted
memory when starting gameplay. The cache settings were changed in the
Flycast harness for this test.

The Dreamcast brush renderer now reads relative vertices and plane
equations from the existing brush records. Those coordinates were
previously copied into separate working arrays during brush setup.
View-space results and the world-file representation use the existing
formats. In the paired 16 and 32 MiB runs this saved 148,128 live bytes
after entity state and 148,168 bytes after precache. The 16 MiB run
grew the opaque list to 144 KiB at gameplay entry, then failed on a
request to extend the heap by 147,456 bytes. On 32 MiB the peak fell
148 KiB, leaving it 1,452 KiB above the stock ceiling. Both 32 MiB
builds produced 773 frames during the first 45 seconds after the final
camera transition.

The 32 MiB allocation trace captured 1,179,648 bytes held by GLdc's
aligned-vector allocations at the gameplay-entry heap peak. After list
growth, that fell to 884,736 bytes. The 294,912-byte difference is the
measured scope for avoiding overlapping list buffers at this transition.
The same trace had 442,936 bytes of CPU lightmap pixels at the peak.
A first-use weather map added about 170 KiB of CPU texture staging,
and a later NETRICSA texture upload requested another 341 KiB
temporarily. The trace build adds 128 KiB of instrumentation and was
used for attribution. The paired builds above provide the heap peaks.

The four rendering settings in `f348bf2` were tested through the
Flycast harness with the same disc and normal precache. The 16 MiB
run failed on the same 147,456-byte heap extension. The 32 MiB run
rendered 801 frames versus 773 in the first 45 seconds after the
second camera. The three GLdc list capacities matched the control.
The tuned run's heap peak was 92 KiB higher, with the same 11,053,632
live bytes after precache. The branch's rendering settings were
kept at their existing values.

### GLdc polygon list growth

With `DC_OWN_GLDC=ON`, GLdc appends polygon records to reusable blocks
while keeping each draw's clipping workspace contiguous. The PowerVR
submitter reads those blocks in the original list order and carries
the clipping state across block boundaries. `DC_GLDC_SEGMENTED_LISTS=OFF`
selects the contiguous list code in the same vendored library for A/B
testing. The immediate-mode vertex vector uses the original allocator.

On the matched 32 MiB Hatshepsut replay, the 32 KiB block trial reduced
the peak by 260 KiB and finished with 128 KiB more list capacity than
the contiguous control. The 8 KiB blocks use 4 KiB rounding for larger
draws. That build reduced the peak by 300 KiB, from 1,436 to 1,136 KiB
over the stock heap ceiling. It finished with 80 KiB more list capacity
than the control. The settled heap break was 548 KiB lower, with about
83 KiB more live memory. The 8 KiB build rendered 802 frames in the first
45 seconds after the second camera, compared with 798 in the control.

The 16 MiB builds used normal precache and cleared both opening cameras.
The contiguous list first failed on a 147,456-byte heap extension.
The 8 KiB block build grew the opaque list to 328 KiB, then failed
on a 24,576-byte heap extension, 16 KiB above the stock ceiling.
Stable gameplay still needs more resident savings. The tests use the
120-polygon profile, the 64 KiB game stack and LTO.

### Resident brush data and lightmaps

View-space brush mapping vectors are now built when a screen polygon
needs them. The renderer uses the existing projection arithmetic and
the brush records still contain the original coordinates and mapping.
This saved 106,088 live bytes after entity state and 106,120 bytes
after precache.

The optional `uploadonlyshadows` setting in `DCOPTS.TXT` stages static
lightmap pixels only when they need to be uploaded. Dynamic lightmaps
keep their original CPU cache. The original eviction policy still
accounts for uploaded maps. The Hatshepsut replay reported 432 KiB
of CPU lightmap cache before this change and 0 KiB with it enabled.

The screen-polygon stack now reuses its blocks between frames. This
removed a 151,556-byte consolidation allocation at gameplay entry.
These changes lowered the 32 MiB peak from 1,136 to 592 KiB above the
stock heap ceiling. The 16 MiB run got through the weather-map reload
and reached a later GLdc allocation, but stopped before movement.

The optional `compactrainmaps` setting streams the blue channel of a
version-4, single-frame weather texture into a CPU height map. Rain
sampling uses that channel directly. Unsupported formats and textures
with color adjustments use the regular texture reader. Hatshepsut
used 32,768 bytes for its height samples and avoided the 170 KiB
full-color mip chain reload at gameplay entry.

With all four changes enabled, stock Flycast rendered at least 12
frames after the second camera before running out of memory as the
NETRICSA texture began loading. The 32 MiB replay completed the
movement sequence with a peak 456 KiB above the stock ceiling.
That is 680 KiB below the GLdc-block baseline. The 32 MiB run
settled about 665 KiB lower in live RAM than that baseline.

### NETRICSA picture memory

The optional `compactnetricsa` setting in `DCOPTS.TXT` keeps message
pictures within the normal Dreamcast texture budget. It avoids a
second load at full resolution after the initial budgeted load.
NETRICSA still draws its messages, text and pictures. The tested
texture profile uses smaller picture textures, capped at the normal
64-by-64 texture area for square images.

The same setting reduces the ZIP read window for assets under
`Textures/Computer/` to 4 KiB. Deflated images used a 32 KiB window
previously. Image layout and the source archive bytes are independent
of that read window.

The original Hatshepsut replay used to fail in 16 MiB when loading
the first NETRICSA texture. With `compactnetricsa`, both RAM modes
loaded the background and first message picture and kept rendering.
On the matched 32 MiB run, the peak fell 468 KiB, from 456 KiB above
the stock ceiling to 12 KiB below it. The ordinary compressed
archives worked. An additional Flycast comparison using ZIP-stored
computer textures lowered the peak another 44 KiB.

A follow-up replay used Start to close NETRICSA before moving. In
16 MiB, the engine registered forward input and rendered through
frame 828, then rejected a 20,480-byte heap extension whose end
would have been 8 KiB above the stock ceiling. In the 32 MiB
movement replay, the peak was 708 KiB above that ceiling. The opaque
and translucent lists grew to 700 and 788 KiB as the player moved.

### Merged Hatshepsut replay (2026-12-02)

At `7b99245`, the 16 MiB Flycast build with compressed NETRICSA
textures stopped while opening the first picture. Its heap
extension would have crossed the stock ceiling by 4 KiB. The
32 MiB movement replay peaked 244 KiB over the ceiling, down
from 708 KiB before the merge.

A disc with the same executable and 111 computer textures stored
uncompressed loaded NETRICSA and registered forward movement in
16 MiB. It then failed on a 28,704-byte GLdc polygon block at
frame 791. The requested heap extension would have crossed the
ceiling by 8 KiB. The 32 MiB run completed the movement replay
with a peak 316 KiB above the ceiling. The replay can reach
different views when input and frame timing vary.

The repack preserved each texture byte-for-byte and added 5.8 MiB
to the disc. The next comparison measures used and idle GLdc
blocks during the first movement, to check whether an idle block
can supply that allocation.

The 16 MiB trace found 328 KiB idle in the opaque list at the
failure, including a 68 KiB block. The translucent list held
232 KiB of idle blocks, with a largest block of 24 KiB. That
accounts for the failed request despite substantial total
idle capacity.

With `shareglblocks` in `DCOPTS.TXT`, GLdc looks for a fitting
spare block in other lists when its own spares are too small. The
stock run borrowed a 52 KiB opaque block for a 26,688-byte
translucent draw and reached frame 797, six frames beyond the
control. It then failed on a 20 KiB heap extension whose caller
still needs attribution. The requested heap break was 12 KiB above
the KallistiOS ceiling.

In the first 45 seconds after the second camera, the 32 MiB run
completed the same movement replay. Peak heap fell 64 KiB, from
316 KiB to 252 KiB above the stock ceiling. At the end of that
window, retained polygon capacity fell 56 KiB, all in the
translucent list. The control produced 482 frames and the trial 476.
This single replay pair does not establish a performance difference.

A second 16 MiB replay with an allocation-failure probe reached a
different view and instead failed on a 53,280-byte polygon block.
The opaque list had no idle blocks, and the largest idle translucent
block was 24 KiB. The system heap held 92,536 free bytes across its
top chunk and 71 other chunks. The largest was 16,528 bytes. The
49,152-byte heap extension would have landed exactly at the ceiling,
which KallistiOS rejects. This run could not identify the caller of
the original replay's 20 KiB extension.

Choosing the smallest fitting spare across all lists further reduced
the 32 MiB peak from 252 KiB to 72 KiB above the stock ceiling. The
diagnostic build used for this comparison added 108 bytes to the
program image and used 1,032 KiB of polygon block capacity at the end
of the 45-second window, down from 1,220 KiB in the first sharing
trial. Both runs produced 476 frames in that window.

The smallest-fit 16 MiB replay still failed on a 53,280-byte polygon
block at frame 746. The largest spare was 24 KiB in either used list,
and the largest free chunk in the heap was 16,528 bytes. Those sizes
motivate testing smaller submissions when a full draw cannot fit in
reusable polygon storage.

The batching trial divided unscissored indexed triangle draws into
batches of up to 381 vertices when the original draw could not fit in
a reusable block. In 16 MiB, Sam's world position changed after the
first forward input and the run reached frame 782 before a 32,800-byte
polygon allocation failed. In 32 MiB, the replay completed with 479
frames, a 144 KiB peak above the stock ceiling and 1,080 KiB of polygon
capacity. The smallest-fit build had a 72 KiB peak above that ceiling.
This branch retains the smallest-fit allocator. The batching change
was left out because it increased the measured peak.

### Packed polygon records on the merged build

Claude's `dreamcast-merged` commit `1307aba` was tested in a separate
worktree with `DC_GLDC_COMPACT_VERTICES` enabled and disabled. Both
builds used vendored segmented GLdc, a 64 KiB game stack, LTO, normal
entity precache and stored models and computer textures. Both program
images occupied 3,607,056 bytes of text, data and BSS.

| Polygon records | Flycast RAM | Peak through 45 s after second camera | List capacity | Draw scratch |
| --- | ---: | ---: | ---: | ---: |
| 64 bytes | 16 MiB | 16 KiB below ceiling at failure | 960 KiB | 0 KiB |
| 64 bytes | 32 MiB | 252 KiB above ceiling | 1,208 KiB | 0 KiB |
| 32 bytes | 16 MiB | 308 KiB below ceiling | 576 KiB | 80 KiB |
| 32 bytes | 32 MiB | 308 KiB below ceiling | 576 KiB | 80 KiB |

The matched 32 MiB peak fell 560 KiB. The unpacked stock run stopped
on a 28,704-byte polygon block request. Both packed runs loaded
Hatshepsut, closed NETRICSA, moved Sam through the opening area and
continued rendering the scene through the 120-second checkpoint.
By then the heap peak was 284 KiB below the ceiling in both modes.
Their first 45 seconds produced 469 frames each, compared with 480
in the unpacked 32 MiB run.

At the 45-second checkpoint, the packed lists retained 316 KiB opaque,
8 KiB punch-through and 252 KiB translucent. The unpacked 32 MiB
control retained 644 KiB opaque, 16 KiB punch-through and 548 KiB
translucent. A separate on-screen replay showed textured world
geometry, the weapon and the HUD in packed 16 MiB mode. The packed
and unpacked screenshots were taken from different camera positions,
so the visual check covered those elements rather than image parity.

A separate stock run used the exact same packed executable and kept
the original compressed computer textures. It loaded and closed
NETRICSA and stayed in gameplay for about 63 seconds after the second
camera, until a scripted button opened the in-game menu. The peak
stayed 264 KiB below the ceiling. The computer-texture repack was
unnecessary for this replay. Validation on a physical Dreamcast is
still pending.

### Five campaign levels on `b7a3192`

All five levels failed during loading in 16 MiB Flycast. Both stock
profiles stopped at the same stage for each level. At 32 MiB, all ten
replays loaded and completed a minute of gameplay after the opening
cameras and NETRICSA cleared.

The table shows sampled heap peaks in KiB relative to the stock
KallistiOS ceiling at `0x8cff0000`. The switches profile contains only
`uploadonlyshadows`, `compactrainmaps`, and `compactnetricsa`.

| Level | Where both 16 MiB profiles failed | 16 MiB loading peak | 32 MiB default loading / gameplay | 32 MiB switches loading / gameplay |
| --- | --- | ---: | ---: | ---: |
| Sand Canyon | World preparation, after 60% | -100 | +3,268 / +3,096 | +2,736 / +2,992 |
| Moon Mountains | Entity precache, after 0% | -12 | +2,876 / +2,432 | +1,892 / +1,892 |
| Karnak | Model preload, after 25% | -108 | +16,092 / +16,320 | +15,604 / +16,328 |
| Sacred Yards | Model preload, after 75% | -4 | +8,076 / +7,968 | +7,684 / +7,684 |
| The Great Pyramid | Entity loading, after 0% | -4 | +6,472 / +6,416 | +5,772 / +5,908 |

Karnak had 64 KiB of heap headroom in the default 32 MiB replay and
56 KiB with the switches. The separate allocation-trace build added
128 KiB of trace storage and exhausted memory at 29.6 seconds into
Karnak's default gameplay window. The trace shows 3,240,792 B in
brush polygon arrays and 2,289,824 B in model polygon vertex arrays
among its largest live call sites. Per-phase GLdc capacities, failure
requests and live allocation rankings for all twenty cases are in
the [five-level Flycast matrix](benchmarks/flycast-five-level-memory-matrix.md).

### Moon Mountains model-preload follow-up

Adding only `nomodelpreload` to the three-switch profile cut live heap
by 4.42 MiB immediately after dictionary preload. By the end of entity
loading, both profiles held 69 models and the difference was 328 bytes.
The 16 MiB replays both failed on the same 32 KiB file-stream allocation
at the start of precache. The 32 MiB replays completed the minute, with
loading peaks of 1,892 KiB above the stock ceiling in both cases and
gameplay peaks of 1,892 KiB with the three switches and 1,932 KiB with
`nomodelpreload` added. See the [Moon Mountains A/B report](benchmarks/flycast-moon-mountains-nomodelpreload.md).

### Moon Mountains on 16 MiB with a world-model cap

Moon Mountains loaded and completed its first minute of gameplay in
16 MiB Flycast with standard entity precache and this `DCOPTS.TXT`:

```text
uploadonlyshadows
compactrainmaps
compactnetricsa
lowrammodelmips=120
```

The loading and gameplay peaks were 844 KiB and 804 KiB below the
stock ceiling. The cap cut the matched 32 MiB gameplay peak by 2,696 KiB
and can select coarser existing world-model mips. Deferring entity
precache alone let the 16 MiB run load before it failed on a 198,144-byte
allocation early in gameplay. The combined profile completed the minute
with 808 KiB of headroom. These were direct level starts in Flycast.
See the [entity precache and model residency report](benchmarks/flycast-moon-mountains-residency.md).

### Campaign replays with the 120-polygon cap

The [campaign benchmark](benchmarks/flycast-campaign-stock-ram.md) tracks
matched 16 MiB and 32 MiB replays with the Moon Mountains switches. In
Sand Canyon the cap cut the 32 MiB gameplay peak by 2,308 KiB. The 16 MiB
replay completed loading and exhausted RAM on a 59,396-byte renderer
allocation before the movement test. Expanded RAM helps quantify the
remaining gap even when the stock replay stops early. Dunes, Suburbs and
Sewers completed the first minute in both modes with 1,812 KiB, 2,156 KiB
and 2,616 KiB of stock heap headroom in gameplay, respectively.

Hatshepsut completed loading, the opening cameras, NETRICSA and the first
minute of movement in both modes when the four Moon Mountains switches
were paired with `smallgllists`, `lazyeffectframes`, `streamaica`,
`streamtexframes` and `shareglblocks`. This kept standard entity precache
and the original compressed assets. The 32 MiB comparison showed a
472 KiB lower gameplay peak. The stock run had 208 KiB of loading
headroom and 172 KiB during gameplay. A three-minute follow-up in both
modes held that gameplay peak and recorded changes in the player's world
position. Each reported pass is a direct level start in Flycast.

The campaign table covers all 15 levels in both RAM modes with the four
Moon Mountains switches. Every level completed the 32 MiB replay. Karnak
had the largest stock-RAM gap at 11,820 KiB above the stock ceiling during
gameplay. The table also records the stock pass on Moon Mountains, the
first-level profile above, and follow-up trials on tighter maps.

Oasis completed the minute on 16 MiB and 32 MiB with the smaller loading
profile, an 80-polygon cap and ZIP-stored NETRICSA textures. The decoded
textures matched the original archive. Entity precache stayed enabled.
The stock loading and gameplay peaks had 236 KiB and 136 KiB of headroom.
Compared with the four-switch 32 MiB run, gameplay used 436 KiB less heap
at its peak. The 80-polygon cap can select coarser existing world models.

Sand Canyon completed the minute in both modes with the same smaller
loading profile and stored NETRICSA textures, using a 60-polygon cap.
Standard entity precache and the original sound archive were used. The
16 MiB replay had 80 KiB of loading headroom and 20 KiB during gameplay.
The 32 MiB gameplay peak dropped 52 KiB from the otherwise identical
80-polygon profile. The 60-polygon cap can further reduce model detail.

With `streamaica` enabled, the WAV read-window change reduces the
compressed archive staging cap from 32 KiB to 4 KiB per open WAV. In the
smaller Hatshepsut profile, gameplay peak fell another 36 KiB in both modes.
Sand Canyon also completed the minute with the 80-polygon cap,
stored NETRICSA textures, two stored WAVs and deferred precache. The
matched 32 MiB gameplay peak fell 24 KiB. The 16 MiB replay previously
failed after 15.1 seconds and completed the minute with 12 KiB of headroom
after the read-window change. The 60-polygon profile above uses standard
precache and has greater headroom on this route.

Dreamcast model polygon references now occupy four bytes each for the
stock assets, down from eight. Larger indices retain their full values
through a fallback representation. The matched 32 MiB tests showed
gameplay peak reductions of 208 to 324 KiB. With both source changes,
Hatshepsut finished its 16 MiB replay
with 404 KiB of gameplay headroom. Sand Canyon ran the 80-polygon profile
with 68 KiB to spare, using stored NETRICSA textures, standard entity
precache, and the original compressed sound archive. See the
[compact model reference benchmarks](benchmarks/flycast-compact-model-refs.md).

The combined build completed matched 16 MiB and 32 MiB replays on
Hatshepsut, Sand Canyon, Moon Mountains, Oasis, Dunes, Suburbs and Sewers.
The campaign table records the disc profile and memory headroom for each
of those direct starts.

With deferred precache and the 80-polygon profile, Tomb of Ramses loaded
in 16 MiB before a model preparation allocation failed. Metropolis ran
35.6 seconds of gameplay and stopped on a 75,780-byte screen-polygon
allocation. Alley of the Sphinxes ran 10.4 seconds in the 60-polygon
deferred-precache profile. Its matched 32 MiB replay accepted a 192 KiB
heap extension and released it within 26 vblanks. The stock replay failed
at that extension. The archived results include both RAM modes and the
earlier NETRICSA and precache trials.

The Alley trace attributed the spike to version 3 texture conversion.
It requested 196,596 bytes for expanded frames while the 98,298-byte
packed source was live. The bounded ZIP history trial saved 31,744 bytes
when initializing the opening message's inflater. Its gameplay peak
changes varied by profile, and the stock Alley replay still exhausted RAM.

Alley of the Sphinxes completed the full minute in both RAM modes with
the 60-polygon profile, stored NETRICSA textures, deferred precache and
the Headman projectile animation converted to version 4. This lets
`streamtexframes` stage the nine-frame projectile one frame at a time.
Both runs retained 296 KiB of loading headroom and 136 KiB during gameplay.
The matched 32 MiB gameplay peak fell 284 KiB.

The archive helper prepares copies of the two archives used by the
tested stored-NETRICSA profiles. Use a separate test-data directory that
also contains the rest of the game data and the loose `Levels` folder.
The optional `--projectile-v4` switch reproduces the Alley media trial.
Both generated archives matched the tested archives byte-for-byte.

```sh
python3 SamTFE/Sources/dreamcast/prepare_stock_ram_gro.py \
  /path/to/game/1_00c.gro /path/to/test-data/1_00c.gro --projectile-v4
python3 SamTFE/Sources/dreamcast/prepare_stock_ram_gro.py \
  SamTFE/SE1_10b.gro /path/to/test-data/SE1_10b.gro
```

Omit `--projectile-v4` for the Sand Canyon and Oasis profiles. For the
Alley disc, append `gam_iPrecachePolicy = 0;` to the test checkout's
`SamTFE/Scripts/Game_startup.ini` and put these lines in the test-data
directory's `DCOPTS.TXT`:

```text
uploadonlyshadows
compactrainmaps
compactnetricsa
lowrammodelmips=60
smallgllists
lazyeffectframes
streamaica
streamtexframes
shareglblocks
```

Pass the test-data directory to `make_disc.sh`. It copies the startup
script from the checkout and the prepared archives from the data directory.
The packaged startup setting reproduced the loading and gameplay peaks in
both RAM modes. The Flycast harness selected the map and sent controller input.

With this disc profile, the 32 MiB gameplay peak fell another 88 KiB in
Metropolis and 172 KiB in Tomb of Ramses relative to the deferred
80-polygon profile. Metropolis still exceeded the stock ceiling by 1,064 KiB
on the completed 32 MiB replay. Its stock run stopped 35.6 seconds into
the provisional gameplay window while simulation was still stalled on
cold assets. Tomb of Ramses still stopped after adding the player on
stock RAM. Its completed 32 MiB replay peaked 1,844 KiB over the stock
ceiling. The paired allocation traces put resident brush polygons first
on both maps and show another 2.2 MiB of shadow layer records and masks
in Tomb of Ramses.

### Packed shadow layer rectangles

On Dreamcast each shadow layer keeps its rectangle in 4 bytes when the
coordinates fit. Larger and negative coordinates retain all four 32-bit
values in a separate record. The layer shrank from 56 to 44 bytes, and the
old and current world file formats still read and write four 32-bit values.
A 32-bit host test round-tripped 20,736 coordinate boundary combinations.

Matched Flycast replays measured these changes with the same disc data and
60-polygon profile. The live heap measurements agreed in both RAM modes.

| Level | Live heap saved after world setup | 32 MiB loading / gameplay peak reduction |
| --- | ---: | ---: |
| Hatshepsut | 154,864 B | 132 / 132 KiB |
| Tomb of Ramses | 422,896 B | 412 / 336 KiB |
| Metropolis | 96,168 B | 96 / 356 KiB |

Hatshepsut completed a minute in both modes with 1,720 KiB of stock gameplay
headroom. Tomb of Ramses still ran out of stock RAM before gameplay, 31
emulated seconds later in the replay than the control. Metropolis still
failed before sustained simulation on stock RAM, on an 8,224-byte GLdc
polygon block. Both finished in 32 MiB. The Metropolis movement replays
ended in different views, reflected in their draw counts, so the live heap
and loading peak are the direct comparisons for that map.
The follow-up with the player stationary lowered the 32 MiB gameplay peak
by 92 KiB and rendered 417 frames against 418 in the control over one minute.

### Shared brush texture mappings

Dreamcast brush textures now share a mapping when its six 32-bit values
match byte for byte. The world file layout stays the same. The pass over
all 15 campaign world files found, for example, 14,517 texture mappings on
Tomb of Ramses with only 1,017 distinct byte sequences. The executable's
BSS grew by 4,128 B. A 32-bit host test exercised 10,000 mappings with
overlapping lifetimes and verified that destruction released every entry.

| Level | Additional live heap saved | Additional 32 MiB loading / gameplay peak reduction |
| --- | ---: | ---: |
| Hatshepsut | 141,560 B | 132 / 136 KiB |
| Tomb of Ramses | 249,416 B | 240 / 276 KiB |
| Metropolis | 184,960 B | 176 / 176 KiB |

These rows compare the same disc profile against packed shadow rectangles
alone. Both changes together left Sand Canyon with 172 KiB and Alley of the
Sphinxes with 244 KiB of stock gameplay headroom. Both passed in both RAM
modes. Sand Canyon kept standard precache and the 80-polygon cap.

Tomb of Ramses reached its first world frames on stock RAM before failing
on the 134,568-byte single-shotgun animation array. Metropolis still failed
on the 8,224-byte GLdc block before sustained simulation. Both finished
the minute in 32 MiB, peaking 1,232 KiB and 532 KiB above the stock ceiling,
respectively.

### Shared brush triangle indices

Brushes loaded from disc share the index arrays for five common triangle
and quad layouts. The loader checks the entire sequence, and other layouts
keep their own array. Editing a shared sequence copies it before writing.
The renderer reads the original indices directly and the serialized format
is unchanged. A host test checked all five patterns, arbitrary layouts, and
copies that are edited after they are shared.

| Level | Additional live heap saved | Additional 32 MiB loading / gameplay peak reduction |
| --- | ---: | ---: |
| Hatshepsut | 89,504 B | 96 / 92 KiB |
| Sand Canyon | 92,304 B | 88 / 108 KiB |
| Tomb of Ramses | 127,496 B | 124 / 124 KiB |
| Metropolis | 103,048 B | 100 / 100 KiB |
| Alley of the Sphinxes | 49,096 B | 48 / 44 KiB |

Hatshepsut passed three uninterrupted minutes in both RAM modes using the
120-polygon profile, standard precache and the original compressed archives.
The stock replay had 776 KiB of loading and 740 KiB of gameplay headroom.
Sand Canyon and Alley of the Sphinxes also passed in both modes, with 280 KiB
and 288 KiB of stock gameplay headroom respectively.

With the 60-polygon profile, Tomb of Ramses now gets past the 134,568-byte
array on stock RAM and stops on a 96-byte model load allocation.
Metropolis avoids its former GLdc allocation failure
and stops on a 15,360-byte request during model rendering. Their completed
32 MiB replays peaked 1,108 KiB and 432 KiB above the stock ceiling,
respectively.

Adding `smallglimmediate` to the same disc profile shrank GLdc's initial
immediate-mode allocation from 192 to 16 KiB. Both maps saved another
176 KiB of live heap after world setup and at the completed 32 MiB gameplay
peak. Their peaks remained 932 KiB over the stock ceiling on Tomb of Ramses
and 256 KiB over on Metropolis. The 16 MiB runs still stopped before
sustained simulation. Tomb failed a 14,336-byte allocation and Metropolis
could not allocate a 61,472-byte GLdc polygon block while it had 36 KiB of
heap growth left.

### Packing compact GLdc draws across blocks

The packed vertex path fills the space left in the current list block and
continues in 8 KiB blocks. Metropolis no longer needs a contiguous 61,472 B
block to record that draw. A host comparison submitted 240 matching command
streams through the Dreamcast clipping and list traversal code, including
texture headers, tile clipping and strips spanning block boundaries.

On the same 60-polygon disc profile with `smallglimmediate`, the completed
32 MiB gameplay peaks fell 44 KiB on Metropolis and 112 KiB on Tomb of
Ramses. These are movement replay peaks. The resulting views differed, so
they include changes in the rendering workload. The stock Metropolis run
reached a smaller polygon block allocation after first running out of RAM
initializing the Crosshair1 texture inflater. Tomb still ran out of stock
RAM before sustained simulation. Alley of the Sphinxes passed the minute in
both modes with 500 KiB of gameplay headroom relative to the stock ceiling.
The matched Alley control with `smallglimmediate` had 464 KiB of headroom.

### Bounded GLdc draw scratch

Filled indexed triangles use batches that fit in 32 KiB of draw scratch.
Scissor input is generated at the end of its reservation so the expanded
output cannot overwrite vertices that still need to be clipped. A host
test compared 80 triangle and quad scenes against separate input storage.

| Level | Draw scratch at the 32 MiB peak, before / after | 32 MiB gameplay peak reduction |
| --- | ---: | ---: |
| Metropolis | 128 / 32 KiB | 104 KiB |
| Tomb of Ramses | 80 / 32 KiB | 36 KiB |

Both maps still stopped before sustained simulation on stock RAM. Metropolis
reached the opening NETRICSA message and exhausted RAM initializing its
inflater. The isolated trial that stored only Crosshair1 removed the crosshair
inflater error from the previous build, but the 32 MiB gameplay peak stayed
212 KiB above stock and the stock run still failed.

Hatshepsut completed the minute with the original archives, standard
precache and its 120-polygon profile in both RAM modes. The stock run had
840 KiB of gameplay headroom.

The 32 MiB stationary Metropolis comparison held its view after the opening
scene. Both builds rendered 400 frames and reported 132.7 ms per frame in
the final sample. Bounded scratch lowered the gameplay peak by 104 KiB on
that route as well.

With the opening message and crosshair stored on disc, the 40-polygon
Metropolis profile cleared NETRICSA and reached nine seconds on the stock
gameplay timer before a 32 KiB archive buffer allocation failed. The
completed 32 MiB replay peaked 52 KiB above the stock ceiling. This option
can select coarser world-model mips than the 60-polygon profile.

Storing the already streamable Headman projectile texture as well lowered
that 32 MiB peak another 36 KiB, to 16 KiB over stock. The stock run got
past the projectile texture load and stopped 12.2 seconds after its
post-NETRICSA timer began. Changing ZIP storage preserved all three
extracted files byte for byte. The two prepared archives matched the test
disc archives byte for byte.

To reproduce the Metropolis media, use the archive commands above with
`--metropolis-assets` on both invocations and `--projectile-v4` on
`1_00c.gro`. Keep the deferred-precache startup script and the same disc
settings, with `smallglimmediate` and `lowrammodelmips=40`.

Reducing only the world-model cap to `lowrammodelmips=30` completed the
first minute in both RAM modes with the 64 KiB game thread stack. The stock
run had 48 KiB of loading headroom and 16 KiB during gameplay. Sampled
player coordinates confirmed movement. The 32 MiB gameplay peak dropped
32 KiB relative to the otherwise identical 40-polygon profile.

The extended replay with the 64 KiB stack hit a 19,008 B allocation at
13.4 seconds after NETRICSA on stock RAM. An independent build with
`-DDC_GAME_STACK_KIB=40` completed three uninterrupted minutes in both
RAM modes with the 30-polygon cap. The stock peak had 40 KiB of gameplay
headroom. The sampled stack high water was 19,280 B of 40,960 B.
The 40-polygon build with that stack reached the stock ceiling on its
completed 32 MiB run. Its stock replay stopped on a 4 KiB archive buffer.

Deferring the 16 KiB immediate-mode vertex allocation saved that reservation
only until the opening sequence first used it. Both RAM modes used 16,296 B
less live heap after world setup and had allocated the full buffer before
NETRICSA closed. The stock replay reached 13.6 seconds then failed on a
4,032 B allocation in `ModelMipInfo::Read_t`. The 32 MiB replay finished
three minutes at 12 KiB over the stock ceiling, 52 KiB higher than the
matched eager-allocation replay. The branch retains the existing immediate
buffer with the 40 KiB stack profile.

Tomb of Ramses with the same 30-polygon disc and the 64 KiB stack completed
the minute in 32 MiB at 672 KiB over the stock ceiling. The 16 MiB run
stopped before sustained simulation on a 2 KiB model rendering allocation.
The expanded diagnostic still found 1,879,740 B of resident brush polygons
and 1,990,284 B of shadow layer records and masks at its gameplay peak.
Those totals count requested payload bytes from the allocation trace.

The next Tomb of Ramses replays isolate three changes to that resident data.
The polygon shadow mapping uses the same shared storage as brush texture
mappings, reducing each Dreamcast polygon's mapping slot from 24 to 4 B.
Existing and imported non-default mappings retain all six original values.
The layer stores one- to three-byte masks in its existing pointer slot.
For stored masks of 16 to 4,096 bytes, it reuses the engine's run-length
codec when the result saves at least 8 bytes including its header. The
renderer decodes into bounded scratch storage when it needs the mask.
Unchanged masks are read directly, and runtime-generated masks keep the
existing storage path. World and save files retain their existing format.

| Tomb of Ramses change | Live heap saved after setup in either RAM mode | 32 MiB peak reduction during loading / gameplay |
| --- | ---: | ---: |
| Share polygon shadow mappings | 97,024 B | 96 / 96 KiB |
| Inline short shadow masks | 44,816 B | 40 / 36 KiB |
| Compress larger shadow masks | 330,208 B | 324 / 320 KiB |

Together these changes save 472,048 B of live heap after world setup.
Tomb reaches gameplay in stock Flycast and stops three seconds later on a
32 KiB ZIP read-window allocation for `Models/Effects/HeatMaps/Fire02.tex`.
The complete 32 MiB replay peaks 220 KiB over the stock ceiling, down from
672 KiB in the control. In the stationary 32 MiB replay, the final
frame-time sample is 75.1 ms with compression and 75.2 ms with inline masks
alone. Hatshepsut completes the stock first-minute regression replay with
2,436 KiB of gameplay headroom on the same 30-polygon profile.

To reproduce the Fire02.tex archive trial, add `--tomb-fire02` to the
`1_00c.gro` preparation command for the Metropolis media above. The tool
stores the original 32,864-byte heat map without ZIP compression. The
archive grows by 21,434 B. The Dreamcast stream halves this entry's read
window from 32 to 16 KiB and skips inflater setup. The
`SE1_10b.gro` preparation and the 30-polygon replay settings are the same
as in the control.

The stock replay passes the heat-map read and fails at 5.2 seconds after
NETRICSA on a 15,360 B allocation in `RSRenderGroupInternal`. The stock
diagnostic stops at 5.0 seconds on an 8,224 B GLdc polygon block. The
expanded replay completes the minute with its peak 212 KiB above the
stock ceiling, down 8 KiB from the deflated heat-map control.
The confirmation pair uses the same disc and executable. It reproduces
the 5.2-second stock failure and captures the player's position changing
after the first forward input.

The [collision-grid block experiment](benchmarks/flycast-collision-grid-blocks.md)
lowered the 32 MiB gameplay peak by up to 36 KiB on Sand Canyon. Both
stock Sand Canyon replays still exhausted RAM before the movement test.

### Structural memory tests at the 80-polygon model limit

Brush planes retain one mapping axis, texture state records use eight
bytes, models allocate patch descriptors when the asset uses them, and
brushes share BSP leaves and texture animation state. Together the changes
freed 1,253 KiB of live heap in Valley of the Kings, 1,181 KiB in Karnak and
943 KiB in Luxor after entity precache. All three still failed while
loading on stock RAM. Their expanded-RAM gameplay peaks were 3,548, 7,372
and 3,724 KiB above the stock ceiling, respectively.
See the [per-change measurements](benchmarks/flycast-80-structural.md).

Tomb of Ramses and Metropolis completed 60-second stock-RAM controller
replays with the cumulative changes, the 80-polygon threshold, stored
Fire02 and deferred precache. Their gameplay peaks were 224 KiB and
616 KiB below the nominal RAM ceiling, respectively.

A full Tourist playthrough on 16 MiB Flycast completed Hatshepsut,
entered Sand Canyon through the campaign exit and played the first
minute. Releasing unused assets between worlds freed 1,494,008 bytes
of live RAM at the transition. Sand Canyon peaked 528 KiB below
the KallistiOS heap boundary in both loading and the first gameplay
minute. See the [transition report](benchmarks/flycast-hatshepsut-transition.md)
for the control, checkpoint and full replay results.

Sacred Yards and The Great Pyramid also completed their first gameplay
minute on 16 MiB Flycast. These runs use the Release build, four-entry
brush projection blocks, the 80-polygon policy, `nomodelpreload`, and
`gam_iPrecachePolicy = 0;` in `Scripts/Game_startup.ini`. Their gameplay
peaks left 1,424 KiB and 1,964 KiB, respectively, below the KallistiOS
heap boundary. The [structural memory report](benchmarks/flycast-80-structural.md)
records the build and the measurements for each change.

Luxor completed a 60-second controller replay on 16 MiB Flycast with
the 80-polygon threshold and deferred precaching. Smaller screen-polygon
blocks and lossless brush coordinate storage left 512 KiB of headroom
during loading and 216 KiB during gameplay. The compact coordinates
saved 200,056 bytes of live heap before dictionary preload. This brings
the total to 13 campaign maps with a passing first-minute test.
The latest 16 MiB regression passed Hatshepsut and Luxor with 3,736 KiB
and 832 KiB of gameplay headroom, respectively. It includes shared
brush edge endpoints, lazy working planes and smaller collision-grid
pages.
See the [structural memory report](benchmarks/flycast-80-structural.md).

The experimental `shadowmaskspu` disc option stores eligible static
shadow masks in up to 512 KiB of sound RAM. The packed trial saved
574,264 bytes of main RAM before Karnak's dictionary preload. With
compact collision spheres, shared empty strings, compressed editor
coordinates and per-mip render buffers, Valley of the Kings completed
its 60-second 16 MiB Flycast replay with 344 KiB of gameplay headroom.
Karnak completed its first gameplay minute on 16 MiB Flycast, with
224 KiB of loading headroom and 44 KiB of gameplay headroom. A
180-second run on the same build reached the same heap peak. Valley
of the Kings passed the latest stock regression with 1,388 KiB of
gameplay headroom. The final stock regression covered all 15 maps
with the same disc settings across two successive builds. Every
map completed its first gameplay minute. The runs used
`-DDC_GAME_STACK_KIB=48`, vendored compact segmented GLdc, and
`gam_iPrecachePolicy = 0;` in `Scripts/Game_startup.ini`.

For the Karnak disc, add `--karnak-assets` when preparing `1_00c.gro`.
It stores 19 selected models, textures and Scorpman sounds without
ZIP compression and preserves each entry's CRC and uncompressed
size. The option added 792,821 bytes to the tested campaign archive.
These commands prepare both archives from the base game data and the
archive in this repository:

```sh
python3 SamTFE/Sources/dreamcast/prepare_stock_ram_gro.py \
  /path/to/game/1_00c.gro /path/to/test-data/1_00c.gro \
  --projectile-v4 --metropolis-assets --tomb-fire02 --karnak-assets
python3 SamTFE/Sources/dreamcast/prepare_stock_ram_gro.py \
  SamTFE/SE1_10b.gro /path/to/test-data/SE1_10b.gro --metropolis-assets
```

Both rebuilt archives matched the replay archives byte for byte.
The longer Karnak combat replay also uses `--karnak-combat-assets` on
`1_00c.gro` to store the grenade launcher, rocket explosion and shockwave
assets. Add it to the first command above. The rebuilt combat archive
matched the replay disc byte for byte. The [longer-route report](benchmarks/flycast-16mib-full-route-attempts.md)
records how far each combat replay reached on stock RAM.

For an optional faster Dreamcast disc, add `--model-frames-8bit` to the
first archive command. It moves the Dreamcast's 16-bit to 8-bit frame
conversion for current-format non-weapon models to disc preparation.
Per-level model limits and the selection of retained vertices still run
when the level loads. The Karnak Flycast test loaded about 65 seconds
earlier and its `1_00c.gro` was about 9.8 MiB smaller. See the
[load-time measurements](benchmarks/flycast-16mib-transition-9cd550f.md#load-time-experiments).

The optional DCOPTS.TXT `trimmenumemory` switch releases renderer scratch
after stopping a single-player game. It was tested on the Hatshepsut → Stop
Game → Custom Level Karnak route on stock 16 MiB Flycast.
[Warm-load and launcher benchmark](benchmarks/flycast-b652-karnak-hardware-crashes.md)

For the Headman body trial, pass `--model-lod --meshoptimizer-library PATH`
when preparing the main archive. Build the host library with
`-DMESHOPT_BUILD_SHARED_LIBS=ON`. The trial uses the source animation samples,
protected texture seams and part borders, and the original collision boxes
and attachment positions. It can be combined with `--model-frames-8bit`.
The [Headman benchmark](benchmarks/flycast-b652-headman-model-lod.md) has the
visual comparison and stock-memory measurements.

Add `--model-lod-enemy kleer` to bake just the Kleer instead. The
[Kleer benchmark](benchmarks/flycast-b652-kleer-model-lod.md) records the
matched in-game captures and stock-RAM measurements.

Add `--adpcm-sounds` as well to store the WAV sounds already encoded to
the AICA's 4-bit ADPCM. The console then copies them straight into sound
RAM instead of reading 16-bit PCM and encoding it while the level loads, so
it reads about a quarter of the sound bytes. They sound the same: the
converter (`adpcm_sounds.py`) makes exactly the bytes the console would, and
`test_adpcm_sounds.sh` checks that against the console's own encoder.
Sounds above 44,100 Hz or not plain PCM stay as WAV and load as before.

To prepare native PowerVR textures for several levels, pass their world
files to the same archive tool:

```sh
python3 prepare_stock_ram_gro.py stock/1_00c.gro prepared/1_00c.gro \
  --native-textures stock/Levels/01_Hatshepsut.wld stock/Levels/02_SandCanyon.wld \
  --pvrtex /path/to/pvrtex
```

The tool reads each world's serialized texture dependencies and selects
up to 20 large opaque single-frame textures for VQ and up to four small
ones for PAL8. It encodes shared selections once. The VRAM estimate
covers the selected base-level payloads at stock Dreamcast dimensions.
The original RGB data remains available for the loader's fallback.
The `--karnak-textures` option retains the original Karnak selection.

The optional `weaponcachepressure` disc switch also frees inactive
weapon models and textures when stock RAM is nearly full. Karnak reclaimed
228,688 bytes across three measured sweeps and loaded both launchers.
See the longer-route report for the remaining failure point.

The optional `karnakflatshadows` switch frees about 928 KiB of live heap
in single-player Karnak. Eligible static surfaces use one baked lighting
color per polygon, so fine static shadow detail is lost on those surfaces.
Dynamic and interactive lights retain their normal layers. See the
[Karnak measurements](benchmarks/flycast-16mib-full-route-attempts.md#karnak-static-lighting)
for the stock Flycast test.

Use these `DCOPTS.TXT` settings with the prepared campaign data:

```text
nomodelpreload
smallglimmediate
uploadonlyshadows
compactrainmaps
compactnetricsa
lowrammodelmips=80
smallgllists
lazyeffectframes
streamaica
streamtexframes
shareglblocks
shadowmaskspu
coldmodelspu
streamopaque
```

The [structural memory report](benchmarks/flycast-80-structural.md)
records the matched checkpoints and memory measurements.

The [continuous Normal campaign test](benchmarks/flycast-stock-normal-campaign.md)
on one stock 16 MiB disc completed the first three levels through their real
exits. The transition from Tomb of Ramses ran out of memory while preparing
Valley of the Kings. A separate Karnak run with `please giveall` reached the
opening corridor fight and exhausted the heap after switching to rockets.

The [follow-up on stock 16 MiB](benchmarks/flycast-16mib-transition-9cd550f.md)
crossed the Tomb exit into Valley and played the opening fight with 612 KiB
of sampled headroom using Valley's per-level shadow setting. The engine also
releases the departing level's renderer scratch and unused weapon assets at
world changes. A heavier Tomb exit reclaimed 1.76 MiB of renderer scratch and
passed the Valley opening. Karnak's per-level weapon cache sweep passed the
earlier weapon switches and reached the first yard.

The [Flycast memory reports](benchmarks/) contain the measurement tables,
allocation traces and replay results for the work described above.
The [campaign and Tomb exit stress report](benchmarks/flycast-campaign-2df13e6.md)
records the stock campaign progress and the Tommy Gun and minigun comparison.
When available heap growth falls below 2 MiB, Dreamcast decodes the campaign
map background tiles at 128×128 to save 256 KiB of decoded frame storage per
tile. A focused Valley river replay passed the statistics screen and reached
the Oasis link with a temporary 112 KiB heap budget. The continuous campaign
still needs to verify that exit.

### Reading the log

Everything the port prints starts with `SSDC:`. Every few seconds it prints
the frame time split (game / draw / swap), RAM and video RAM use, GL texture
names in use, sound channels and, with `DC_PROFILE`, the engine's own
profile. A watchdog prints the program counter if no frame arrives for 3 s.
To turn addresses into function names:

```sh
sh-elf-addr2line -f -C -e build/serioussam.elf <addresses>
```

## Controls

| Pad | Action |
|---|---|
| Analog stick | Turn and look |
| Y / A | Forward / back |
| X / B | Strafe left / right |
| R trigger | Fire |
| L trigger | Jump |
| D-pad up / down | Next / previous weapon |
| D-pad left / right | Duck / use |
| Start | Menu |
| A+B+X+Y+Start | Soft reset to the Dreamcast menu |

## What we learned (for anyone porting a PC engine to the Dreamcast)

The longer story is in [`PORT_NOTES.md`](PORT_NOTES.md). The most useful
lessons:

- **Memory is the main problem.** PC-era code assumes virtual memory. Memory
  streams that reserved 128 MB each, temporary buffers sized for the original
  texture and big up-front allocations all had to be found and made to grow
  on demand. A per-load RAM/VRAM log was worth the effort early on.
- **Sound belongs in sound RAM.** Encoding each sound to 4-bit Yamaha ADPCM
  when it loads and playing it on one of the AICA's hardware channels freed
  ~3.8 MB of main RAM in Hatshepsut and fixed crackling at low frame rates.
- **GLdc limits:** a fixed table of 1087 texture names (it asserts when they
  run out), no `glReadPixels`, no `GL_TEXTURE_ENV_COMBINE` (so no
  multitexture: every lightmapped wall is drawn twice or more), and scissor
  clipping that had to be worked around.
- **The serial port is slow.** KallistiOS busy-waits on each character, so
  logging straight to serial stalls the game. A ring buffer drained by a
  low-priority thread fixed that.
- **Low frame rates freeze game time** if the engine runs one game tick per
  frame. Running one tick per elapsed tick interval fixed it.
- **Profile before optimising.** In Hatshepsut a third of the frame turned out
  to be the sky (the background world), not the level geometry.

## Credits and licence

- Serious Engine 1 source © 2002-2012 Croteam, released under the GNU GPL v2.
- Based on [tx00100xt/SeriousSamClassic](https://github.com/tx00100xt/SeriousSamClassic),
  the cross-platform version of the engine.
- [KallistiOS](https://github.com/KallistiOS/KallistiOS) and
  [GLdc](https://gitlab.com/simulant/GLdc) (Kazade / Simulant).
- Ideas (no code) from the [Halo Dreamcast port](https://github.com/ZagTheWag-dev/halo-dreamcast)
  by ZagTheWag-dev and from Sega's Katana SDK documentation.

This port is GPL v2 like the rest of the engine. Serious Sam is a trademark of
Croteam; this is an unofficial fan project.
