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
- Technology Test loads completely (about 1.2 MB RAM left), then failed just
  before the first frame asking for 128 MB. Cause: every CTMemoryStream
  allocated `_ulMaxLenghtOfSavingFile` (128 MB) up front, which only works with
  virtual memory. Fixed: memory streams start at 4 KB and grow (Stream.cpp,
  logs `SSDC: memory stream grew to ...` above 128 KB). Needs testing: next
  step is the first frame of Technology Test.
- Commit cd39d6c makes operator new print
  `SSDC: OUT OF MEMORY: new of ... by <address>` for any future bad sizes.
- Hatshepsut (New Game) has not been retried since the model memory fixes.

## Fixes so far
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
- Get the first frame of Technology Test on screen.
- Hatshepsut: enemy models (Headman, Eyeman) need to fit in memory.
- VMU saves (/ram has no directories), OGG music, controller bindings,
  performance, and removing the debug logging eventually.
