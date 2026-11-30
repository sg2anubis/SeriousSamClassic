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

## Where it stands (2026-11-29)
- Boots, menus render correctly, sound works.
- Technology Test: memory stream fix (b6f75e9) got it past "starting
  session"; the session starts and the player is added. It then runs out of
  RAM for real (42 KB malloc fails) while loading the player's weapons and
  sounds: about 1.2 MB was free after the level, the knife and Colt models,
  their textures and the player sounds need more than that.
- Squeezing RAM: game thread stack 256 -> 128 KB (only ~20 KB used so far),
  unused code dropped at link time (-ffunction-sections/--gc-sections,
  option DC_GC_SECTIONS), build/serioussam.map lists symbol sizes. Check the
  new "program image" size in the log.
- Hatshepsut (New Game) has not been retried since the model memory fixes.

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
