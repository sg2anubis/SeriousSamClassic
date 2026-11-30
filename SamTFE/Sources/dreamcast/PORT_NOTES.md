# Serious Sam TFE Dreamcast port: status notes

Hand-over notes so a new chat can pick up where the last one stopped.
Branch: `dreamcast` on https://github.com/sg2anubis/SeriousSamClassic

## Setup
- DreamSDK R4, KOS v2.2.2, GLdc 1.1.1. VS Code tasks: DC: Configure, DC: Build, DC: Make disc.
- Tested in Flycast with the serial console.
- Game data: D:\DCprojects\SSData (Steam .gro files plus the Levels folder).
- addr2line, from `/d/DCprojects/SeriousSamClassic/SamTFE/Sources/dreamcast` in the DreamSDK shell:
  `sh-elf-addr2line -f -C -e build/serioussam.elf <addresses>`
- DCOPTS.TXT in the data folder holds runtime switches (`nosound`, `nocddma`).

## Where it stands (2026-11-29, evening)
- Technology Test runs on a 32 MB-modded Dreamcast: in the level, 20-44 fps.
  Peak RAM was 2816 KB over 16 MB. Couldn't move or fire (no pad bindings).
- On a stock 16 MB console it runs out while loading the player.
- Biggest peaks in the 32 MB log: 1365 KB temporary buffers for 512x512
  textures (FloorWS08, Body.tex) and the player body models (~1 MB).
- Latest changes, not yet tested:
  - textures are shrunk while they are read (Texture.cpp, DCReadShrunkFrame_t);
  - player body models load at low detail (DC_MAX_PLAYER_POLYGONS 200);
  - engine and game built with -Os, hot files stay -O2 (DC_ENGINE_OS);
  - Controls/Dreamcast.ctl pad layout (Quake III DC style), triggers are
    buttons 16 (L) and 17 (R);
  - 128 KB game stack; "status" line every 10 s with RAM vs 16 MB and fps.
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
