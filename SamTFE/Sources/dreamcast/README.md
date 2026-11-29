# Serious Sam Classic: The First Encounter — Dreamcast port

Work-in-progress port of Serious Engine 1.10 to the Sega Dreamcast using
KallistiOS (KOS). This folder holds the Dreamcast build; the Linux/Windows
build in `../CMakeLists.txt` is untouched.

## Building (DreamSDK / KallistiOS shell)

```sh
cd SamTFE/Sources/dreamcast
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$KOS_BASE/utils/cmake/dreamcast.toolchain.cmake
cmake --build build --target dc_libs
```

You need CMake 3.13+ and a host C++ compiler (`g++`), which is used once to
build the Ecc entity compiler. If no host compiler is available, build Ecc
elsewhere and pass `-DECC=/path/to/ecc`.

## Status

| Part | State |
|---|---|
| Entities, Game, Shaders, safe-math libraries | build for SH-4 |
| Engine library | needs the platform layer below |
| Executable (`-DDC_BUILD_EXE=ON`) | after the engine links |

Still to write in `Engine/Base/Dreamcast` (replacing the SDL files):

- [x] `DCDynamicLoader.cpp` — static symbol table instead of `dlopen`/`dlsym`
- [x] `DCEvents.cpp` — controller → menu key messages
- [ ] Timer (`SDLTimer.cpp`)
- [ ] Input (`SDLInput.cpp`) — analog stick, triggers, buttons for gameplay
- [ ] OpenGL context/adapter (`SDLOpenGL.cpp`, `SDLAdapter.cpp`) → GLdc
- [ ] Sound (`SoundLibrary.cpp`) → KOS sound streaming
- [ ] File system (`UnixFileSystem.cpp`, still includes SDL)
- [ ] Error reporting, `Engine.cpp` init, `GfxLibrary.cpp`, `Adapter.cpp` SDL bits
- [ ] Networking: stub sockets (`CommunicationInterface.cpp`, `GameAgent.cpp`)
- [ ] OGG music (`SoundDecoder.cpp`) — disabled for now
- [ ] Front end: `SeriousSam.cpp`, `MainWindow.cpp` (SDL window/init)

## How it works

- **No dynamic loading.** The engine looks up entity classes, shaders and
  `GAME_Create` by name. `GenStaticSymbols.cmake` generates a sorted table of
  those symbols at build time and `DCDynamicLoader.cpp` binary-searches it.
- **Ecc runs on the host.** Its flex/bison output is committed in `ecc/`, and
  the engine's own parsers in `gen/`, so no flex/bison is needed on Windows.
- **Size.** Release builds use `-O2`; entity logic uses `-Os` to save RAM.
