# Serious Sam Classic: The First Encounter — Dreamcast port

Work-in-progress port of Serious Engine 1.10 to the Sega Dreamcast using
KallistiOS (KOS). This folder holds the Dreamcast build; the Linux/Windows
build in `../CMakeLists.txt` is untouched.

## Building (DreamSDK / KallistiOS shell)

Install the GLdc OpenGL port once (DreamSDK Manager → KallistiOS Ports →
libGL, or `cd $KOS_PORTS/libGL && make install clean`), then:

```sh
cd SamTFE/Sources/dreamcast
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$KOS_BASE/utils/cmake/dreamcast.toolchain.cmake
cmake --build build
```

That produces `build/serioussam.elf` (the KOS toolchain adds the `.elf`) (`--target dc_libs` builds only the libraries).

You need CMake 3.13+ and a host C++ compiler (`g++`), which is used once to
build the Ecc entity compiler. If no host compiler is available, build Ecc
elsewhere and pass `-DECC=/path/to/ecc`.

## Making a disc image

```sh
./make_disc.sh /d/DCprojects/SSData      # folder with your .gro files
```

Builds `build/serioussam.cdi`: the game as a scrambled `1ST_READ.BIN`, your
`.gro` files and the small data folders from this repo. Load it in Flycast or
burn it to a CD-R. Needs `scramble`, `makeip`, `mkisofs` and `cdi4dc`
(DreamSDK ships them; the script says which one is missing).

## Game data

Copy your own Serious Sam Classic: The First Encounter `.gro` files (Steam/GOG
"Classic" version, not HD) next to the executable's data root. At startup the
game looks for `1_00c.gro` in this order and uses the first match:

| Path | When |
|---|---|
| `/pc/SSData/` | running through dcload (PC folder) |
| `/sd/SSData/` | SD card adapter |
| `/cd/` | burned disc / disc image |

Logs and config go to the RAM disk (`/ram/`) for now.

## Status

Everything compiles and links for the SH-4 (tested with an SH-4 GCC 13
cross compiler against the KallistiOS, newlib and GLdc sources). It has not
run on hardware or in Flycast yet.

Platform layer (`Engine/Base/Dreamcast`, `Engine/Graphics/Dreamcast`):

- [x] `DCDynamicLoader.cpp` — static symbol table instead of `dlopen`/`dlsym`
- [x] `DCEvents.cpp` — controller → menu keys (D-pad, A = select, B/Start = back)
- [x] `DCInput.cpp` — controllers as joysticks (stick, triggers, 16 buttons)
- [x] `DCTimer.cpp` — `thd_sleep`; the engine already uses `clock_gettime`
- [x] `DCOpenGL.cpp` + `DCGLBridge.c` — GL "context" and function table on GLdc
- [x] Sound — AICA streaming backend inside `Engine/Sound/SoundLibrary.cpp`
- [x] File system — data root detection in `UnixFileSystem.cpp`
- [x] `DCGameAgent.cpp` — no online server browsing
- [x] Front end — no windows/splash screen, no SDL init
- [ ] OGG music (needs libvorbis/Tremor linked statically)
- [ ] Default Dreamcast controller bindings
- [ ] Texture/sound conversion for the 16 MB RAM / 8 MB VRAM budget
- [ ] Saving to the VMU

## How it works

- **No dynamic loading.** The engine looks up entity classes, shaders and
  `GAME_Create` by name. `GenStaticSymbols.cmake` generates a sorted table of
  those symbols at build time and `DCDynamicLoader.cpp` binary-searches it.
- **Ecc runs on the host.** Its flex/bison output is committed in `ecc/`, and
  the engine's own parsers in `gen/`, so no flex/bison is needed on Windows.
- **Size.** Release builds use `-O2`; entity logic uses `-Os` to save RAM.
  The linked executable is about 4.5 MB.
- **Static linking fixes.** Globals that each shared library used to get its
  own copy of (`LightFixes.h`, the FOV adjusters) and helpers the shaders
  called across library boundaries (`RMRender.cpp`) are adjusted under
  `STATICALLY_LINKED`.
