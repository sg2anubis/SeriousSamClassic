# Serious Sam Classic: The First Encounter - Sega Dreamcast build (KallistiOS)
#
# Separate from ../CMakeLists.txt so the Linux/Windows builds are untouched.
#
# Configure from a DreamSDK / KallistiOS shell (environ.sh sourced):
#
#   cd SamTFE/Sources/dreamcast
#   cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$KOS_BASE/utils/cmake/dreamcast.toolchain.cmake
#   cmake --build build
#
# GLdc (OpenGL for the PowerVR) is built from External/GLdc (see DC_OWN_GLDC).

cmake_minimum_required(VERSION 3.13)
project(SeriousSamDC C CXX)

if(NOT CMAKE_SYSTEM_NAME MATCHES "^[Dd]reamcast$")
  message(FATAL_ERROR
    "This is the Dreamcast build. Configure it with the KallistiOS toolchain:\n"
    "  cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=$KOS_BASE/utils/cmake/dreamcast.toolchain.cmake")
endif()

get_filename_component(SRC "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
include(SourceLists.cmake)


set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# RelWithDebInfo by default while porting: the KOS toolchain then keeps frame
# pointers (so crash stack traces are real) and -g lets sh-elf-addr2line name
# the functions. Debug info doesn't end up in 1ST_READ.BIN, so it costs no RAM.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()
# -O2 instead of CMake's -O3: -O3 bloats code a lot and RAM is 16 MB
set(CMAKE_C_FLAGS_RELEASE "-O2" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS_RELEASE "-O2" CACHE STRING "" FORCE)
# frame pointers kept so crash reports can print a stack trace
set(CMAKE_C_FLAGS_RELWITHDEBINFO "-O2 -g -fno-omit-frame-pointer" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -fno-omit-frame-pointer" CACHE STRING "" FORCE)

# Sounds played by the AICA's hardware channels from sound RAM (ADPCM)
# instead of the engine's software mixer streaming to it. OFF goes back to
# the mixer + snd_stream path.
option(DC_HW_SOUND "Play sounds on the AICA's channels from sound RAM" ON)
if(DC_HW_SOUND)
  add_compile_definitions(DC_HW_SOUND=1)
endif()

# The engine's own profiling timers (render / model / gfx), reported to the
# serial log every 20 s. Off by default: every timer start and stop reads the
# clock with interrupts held, which cost 15-25% of the frame rate on
# Hatshepsut in Flycast. -DDC_PROFILE=ON for builds that need the "engine
# profile" report; the "profile" (PC sampling) and "profilephases" DCOPTS
# switches work without it.
option(DC_PROFILE "Engine profiling timers in the serial log" OFF)
if(DC_PROFILE)
  add_compile_definitions(DC_PROFILE=1)
endif()

# CAnyProjection3D keeps one projection slot (~440 B) instead of all four
# types side by side (1,628 B). Changes a class layout used by the engine
# and the entities, so it must be defined for every target (not PRIVATE).
# Same projection math; only memory differs. OFF until tested on hardware.
option(DC_COMPACT_PROJECTION "One-slot CAnyProjection3D (saves ~1.2 KB per brush in view)" OFF)
if(DC_COMPACT_PROJECTION)
  add_compile_definitions(DC_COMPACT_PROJECTION=1)
endif()

# ---------------------------------------------------------------------------
# Global flags
# ---------------------------------------------------------------------------
add_compile_definitions(
  PLATFORM_UNIX=1          # reuse the POSIX code paths where KOS/newlib has them
  PLATFORM_DREAMCAST=1     # ...and override the rest
  PRAGMA_ONCE=1
  SINGLE_THREADED=1
  STATICALLY_LINKED=1      # entity/game/shader "DLLs" are linked in, see DCDynamicLoader
  USE_PORTABLE_C=1         # no x86 assembly
  SE1_ZLIB=1               # bundled zlib in Engine/zlib
  FIRST_ENCOUNTER=1
  _REENTRANT=1
  _MT=1
  $<$<CONFIG:Release,MinSizeRel,RelWithDebInfo>:NDEBUG=1>
)
# Put every function and global in its own section so the linker can drop the
# ones nothing uses (editor, network, Windows-only code...). Saves RAM because
# the whole program image is loaded into the 16 MB. -DDC_GC_SECTIONS=OFF to
# turn it off if a build ever misbehaves.
option(DC_GC_SECTIONS "Drop unused code and data at link time" ON)
if(DC_GC_SECTIONS)
  add_compile_options(-ffunction-sections -fdata-sections)
endif()
# Link-time optimization: ~330 KB smaller program image (Codex measured
# 339,636 bytes), which is RAM on a 16 MB console. Codex's 16 MB Flycast runs
# that reached gameplay used it. The link prints some existing one-definition
# -rule warnings; they are harmless. GLdc is built with -fno-lto.
# -DDC_LTO=OFF to turn it off.
option(DC_LTO "Link-time optimization (smaller program, needed for 16 MB)" ON)
if(DC_LTO)
  add_compile_options(-flto=4 -ffat-lto-objects)
  add_link_options(-flto=4)
endif()
add_compile_options(
  -fms-extensions
  -fno-strict-aliasing
  # sqrt() etc. never set errno, so GCC can use the SH-4's fsqrt instruction
  # instead of calling newlib's software __ieee754_sqrt (5% of a Karnak fight
  # in the profile, benchmarks/flycast-karnak-profile-82dccde.md)
  -fno-math-errno
  # Warn wherever a pointer is cast to a type needing stricter alignment.
  # A real SH-4 faults on misaligned 2/4-byte access (Flycast allows it):
  # that crashed the first console run (chunk IDs, packet headers).
  -Wcast-align=strict
  -Wno-format-security -Wno-switch -Wno-char-subscripts -Wno-unknown-pragmas
  -Wno-unused-variable -Wno-unused-value -Wno-missing-braces
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-invalid-offsetof>
  $<$<COMPILE_LANGUAGE:CXX>:-Wno-overloaded-virtual>
)
include_directories(
  ${SRC}
  ${SRC}/External/libogg/include
  ${SRC}/External/libvorbis/include
  ${CMAKE_CURRENT_SOURCE_DIR}/gen   # ogg/config_types.h
)

# ---------------------------------------------------------------------------
# Ecc (Entity Class Compiler) - a HOST tool, built at configure time.
# The flex/bison output is committed in dreamcast/ecc, so only a host C++
# compiler is needed (no flex/bison on Windows). Override with -DECC=<path>.
# ---------------------------------------------------------------------------
if(NOT ECC)
  find_program(HOST_CXX NAMES g++ c++ clang++ NO_CMAKE_FIND_ROOT_PATH)
  if(NOT HOST_CXX)
    message(FATAL_ERROR "No host C++ compiler found to build Ecc. Pass -DECC=<path to a prebuilt ecc>.")
  endif()
  set(ECC "${CMAKE_BINARY_DIR}/ecc${CMAKE_HOST_EXECUTABLE_SUFFIX}")
  set(ecc_defs "")
  if(NOT CMAKE_HOST_WIN32)
    set(ecc_defs "-DPLATFORM_UNIX=1")
  endif()
  if(NOT EXISTS "${ECC}")
    message(STATUS "Building host Ecc with ${HOST_CXX}")
    execute_process(
      COMMAND "${HOST_CXX}" -O1 -w ${ecc_defs}
              -I${SRC} -I${CMAKE_CURRENT_SOURCE_DIR}/ecc
              -o "${ECC}"
              ${SRC}/Ecc/Main.cpp
              ${CMAKE_CURRENT_SOURCE_DIR}/ecc/Parser.cpp
              ${CMAKE_CURRENT_SOURCE_DIR}/ecc/Scanner.cpp
      RESULT_VARIABLE ecc_result
      ERROR_VARIABLE ecc_error)
    if(NOT ecc_result EQUAL 0)
      message(FATAL_ERROR "Building Ecc failed:\n${ecc_error}")
    endif()
  endif()
endif()

# Ecc writes Foo.cpp / Foo.h / Foo_tables.h next to Foo.es (same as the Linux build)
set(ENGINE_ENTITIES_CPP "")
set(GAME_ENTITIES_CPP "")
set(ENTITIES_H "")
foreach(stem IN LISTS ENTITY_STEMS)
  add_custom_command(
    OUTPUT "${SRC}/${stem}.cpp" "${SRC}/${stem}.h" "${SRC}/${stem}_tables.h"
    MAIN_DEPENDENCY "${SRC}/${stem}.es"
    DEPENDS "${ECC}"
    WORKING_DIRECTORY "${SRC}"
    COMMAND "${ECC}" "${stem}.es"
    COMMENT "Ecc ${stem}.es")
  list(APPEND ENTITIES_H "${SRC}/${stem}.h" "${SRC}/${stem}_tables.h")
  if(stem MATCHES "^Engine/Classes/")
    list(APPEND ENGINE_ENTITIES_CPP "${SRC}/${stem}.cpp")
  else()
    list(APPEND GAME_ENTITIES_CPP "${SRC}/${stem}.cpp")
  endif()
endforeach()
add_custom_target(ParseEntities DEPENDS ${ENTITIES_H})

# ---------------------------------------------------------------------------
# Static symbol table (replaces dlsym, see Engine/Base/Dreamcast)
# ---------------------------------------------------------------------------
set(STATIC_SYMBOLS_CPP "${CMAKE_BINARY_DIR}/StaticSymbols.cpp")
string(REPLACE ";" "\\;" entity_arg "${ENTITY_STEMS}")
add_custom_command(
  OUTPUT "${STATIC_SYMBOLS_CPP}"
  DEPENDS ${ENTITIES_H} "${CMAKE_CURRENT_SOURCE_DIR}/GenStaticSymbols.cmake"
  COMMAND ${CMAKE_COMMAND} -DSRC=${SRC} -DOUT=${STATIC_SYMBOLS_CPP}
          "-DENTITIES=${entity_arg}"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/GenStaticSymbols.cmake"
  COMMENT "Generating static symbol table")

# ---------------------------------------------------------------------------
# Libraries
# ---------------------------------------------------------------------------
list(TRANSFORM ENGINE_SRCS PREPEND "${SRC}/")
list(TRANSFORM ENGINE_SAFEMATH_SRCS PREPEND "${SRC}/")
list(TRANSFORM ZLIB_SRCS PREPEND "${SRC}/")

list(TRANSFORM ENGINE_GENERATED_SRCS PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")
# the generated parsers include ParsingSymbols.h / ParsingSmbs.h relatively
set_source_files_properties(${ENGINE_GENERATED_SRCS} PROPERTIES
  INCLUDE_DIRECTORIES "${SRC}/Engine/Base;${SRC}/Engine/Ska")

# Dreamcast replacements for the SDL platform files
set(DC_PLATFORM_SRCS
  ${SRC}/Engine/Base/Dreamcast/DCDynamicLoader.cpp  # static symbol table instead of dlopen
  ${SRC}/Engine/Base/Dreamcast/DCEvents.cpp         # controller -> menu key messages
  ${SRC}/Engine/Base/Dreamcast/DCInput.cpp          # controllers as joysticks for gameplay
  ${SRC}/Engine/Base/Dreamcast/DCTimer.cpp
  ${SRC}/Engine/Base/Dreamcast/DCLog.c            # serial log written by a background thread
  ${SRC}/Engine/Base/Dreamcast/DCReadTrace.cpp    # opt-in post-load file and sector timings
  ${SRC}/Engine/Base/Dreamcast/DCCrashScreen.c    # crash report on the TV (no serial cable needed)
  ${SRC}/Engine/Base/Dreamcast/DCProfile.c        # sampling profiler ("profile" in DCOPTS.TXT)
  ${SRC}/Engine/Sound/Dreamcast/DCAicaSound.c     # sounds in sound RAM as ADPCM, AICA channels
  ${SRC}/Engine/Sound/Dreamcast/DCVoices.cpp      # playing sounds -> AICA channels (no mixer)
  ${SRC}/Engine/Base/Dreamcast/DCPosix.cpp          # access() - missing from KOS
  ${SRC}/Engine/Base/Dreamcast/DCFilenamePool.cpp   # "sharedfilenames": one copy per distinct filename
  ${SRC}/Engine/Base/Dreamcast/DCGameAgent.cpp      # no online server browsing
  ${SRC}/Engine/Base/Dreamcast/DCVmu.cpp            # flat RAM disk paths, settings and checkpoints on the VMU
  ${SRC}/Engine/Graphics/Dreamcast/DCOpenGL.cpp     # GL "context" on GLdc
  ${SRC}/Engine/Graphics/Dreamcast/DCGLBridge.c     # engine GL function table -> GLdc
  ${SRC}/Engine/Graphics/Dreamcast/DCNewRenderer.cpp # "newrenderer": NewRenderer draws the static world
)
# (sound: the AICA backend lives in Engine/Sound/SoundLibrary.cpp)

# ---------------------------------------------------------------------------
# GLdc (OpenGL for the PowerVR): our own copy in External/GLdc, the exact
# revision kos-ports installs (d32a07c, "1.1-726-gd32a" in the boot log),
# BSD-2 licensed. Built here so we can change it; first change: the engine's
# 4 x unsigned-byte vertex colours may use GLdc's fast vertex path (before,
# every engine vertex went through the slow generic path). Look for
# "Serious Sam Dreamcast port" in External/GLdc/GL to find our changes.
# -DDC_OWN_GLDC=OFF links kos-ports' libGL again.
# ---------------------------------------------------------------------------
option(DC_OWN_GLDC "Build External/GLdc instead of linking kos-ports' libGL" ON)
option(DC_GLDC_SEGMENTED_LISTS "Grow GLdc polygon lists in reusable blocks" ON)
# 32-byte packed-colour list records instead of 64-byte float-colour ones:
# halves the frame's vertex lists (~1.5 MB in a busy Hatshepsut view) and
# the data copied to the PowerVR. Needs DC_GLDC_SEGMENTED_LISTS.
option(DC_GLDC_COMPACT_VERTICES "Store GLdc polygon lists as 32-byte packed-colour vertices" ON)
if(DC_OWN_GLDC)
  set(GLDC_DIR ${SRC}/External/GLdc)
  set(GLDC_VERSION "1.1-726-gd32a-ssdc")
  configure_file(${GLDC_DIR}/GL/version.c.in ${CMAKE_CURRENT_BINARY_DIR}/gldc_version.c @ONLY)
  add_library(GLdc STATIC
    ${GLDC_DIR}/containers/aligned_vector.c
    ${GLDC_DIR}/containers/named_array.c
    ${GLDC_DIR}/containers/stack.c
    ${GLDC_DIR}/GL/attributes.c
    ${GLDC_DIR}/GL/draw.c
    ${GLDC_DIR}/GL/error.c
    ${GLDC_DIR}/GL/flush.c
    ${GLDC_DIR}/GL/fog.c
    ${GLDC_DIR}/GL/framebuffer.c
    ${GLDC_DIR}/GL/immediate.c
    ${GLDC_DIR}/GL/lighting.c
    ${GLDC_DIR}/GL/matrix.c
    ${GLDC_DIR}/GL/state.c
    ${GLDC_DIR}/GL/texture.c
    ${GLDC_DIR}/GL/tnl_effects.c
    ${GLDC_DIR}/GL/util.c
    ${GLDC_DIR}/GL/alloc/alloc.c
    ${GLDC_DIR}/GL/platforms/sh4.c
    ${CMAKE_CURRENT_BINARY_DIR}/gldc_version.c)
  set_target_properties(GLdc PROPERTIES C_STANDARD 99)
  target_compile_definitions(GLdc PRIVATE BACKEND_KOSPVR)
  if(DC_GLDC_SEGMENTED_LISTS)
    target_sources(GLdc PRIVATE ${GLDC_DIR}/GL/polygon_list.c)
    target_compile_definitions(GLdc PRIVATE GLDC_SEGMENTED_LISTS)
    if(DC_GLDC_COMPACT_VERTICES)
      target_compile_definitions(GLdc PRIVATE GLDC_COMPACT_VERTICES GLDC_BRUSH_TRIAL)
    endif()
  endif()
  # same as GLdc's own release build: -ffast-math, and -O2 (not the -Os the
  # engine gets) - this is per-vertex code
  target_compile_options(GLdc PRIVATE -fno-lto -ffast-math -O2 -Wno-unused-function)
  target_include_directories(GLdc PUBLIC ${GLDC_DIR}/include)
  # render-to-texture needs pvr_scene_begin_rtt, which not every KOS has
  include(CheckSymbolExists)
  set(_dc_try_type ${CMAKE_TRY_COMPILE_TARGET_TYPE})
  set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
  check_symbol_exists(pvr_scene_begin_rtt "kos.h" GLDC_HAVE_PVR_SCENE_BEGIN_RTT)
  set(CMAKE_TRY_COMPILE_TARGET_TYPE ${_dc_try_type})
  if(GLDC_HAVE_PVR_SCENE_BEGIN_RTT)
    target_compile_definitions(GLdc PRIVATE GLDC_HAVE_PVR_SCENE_BEGIN_RTT=1)
  endif()
  set(DC_GL_LIB GLdc)
else()
  set(DC_GL_LIB GL)
endif()

# collision/CSG code must keep strict IEEE math, like the Linux build
add_library(engine_safemath STATIC ${ENGINE_SAFEMATH_SRCS})
target_compile_options(engine_safemath PRIVATE -fno-unsafe-math-optimizations -fno-fast-math)
add_dependencies(engine_safemath ParseEntities)

# ---------------------------------------------------------------------------
# Build number (BuildInfo.cmake): checked on every build, shown in the boot
# log and the main menu, and used by make_disc.ps1 -Nightly.
# ---------------------------------------------------------------------------
get_filename_component(DC_REPO "${SRC}/../.." ABSOLUTE)
set(DC_BUILDINFO_H "${CMAKE_CURRENT_BINARY_DIR}/buildinfo/DCBuildInfo.h")
add_custom_target(dc_buildinfo
  COMMAND ${CMAKE_COMMAND} -DREPO=${DC_REPO} -DOUT_HEADER=${DC_BUILDINFO_H}
          -DOUT_TEXT=${CMAKE_CURRENT_BINARY_DIR}/buildinfo.txt
          -P ${CMAKE_CURRENT_SOURCE_DIR}/BuildInfo.cmake
  BYPRODUCTS ${DC_BUILDINFO_H} ${CMAKE_CURRENT_BINARY_DIR}/buildinfo.txt
  COMMENT "Build number")

# NewRenderer (External/NewRenderer, MIT licence): draws a level's static
# world in "newrenderer" mode (DCOPTS). It needs our GLdc: the list hook and
# the pinned video memory are our changes there.
if(DC_OWN_GLDC)
  add_library(NewRendererHosted STATIC
    ${SRC}/External/NewRenderer/core/rw_scene.c
    ${SRC}/External/NewRenderer/dc/rb_dc.c)
  set_target_properties(NewRendererHosted PROPERTIES C_STANDARD 11 C_EXTENSIONS ON)
  target_include_directories(NewRendererHosted PUBLIC ${SRC}/External/NewRenderer/core)
  target_compile_options(NewRendererHosted PRIVATE -fno-lto -O2 -ffast-math -mfsca)
  set(DC_NEWRENDERER_LIB NewRendererHosted)
endif()

add_library(Engine STATIC
  ${ENGINE_ENTITIES_CPP}
  ${ENGINE_SRCS}
  ${ENGINE_GENERATED_SRCS}
  ${ZLIB_SRCS}
  ${DC_PLATFORM_SRCS}
  ${STATIC_SYMBOLS_CPP})
target_include_directories(Engine PRIVATE ${SRC}/Engine/zlib)
target_include_directories(Engine PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/buildinfo)
add_dependencies(Engine dc_buildinfo)
add_dependencies(Engine ParseEntities)
target_link_libraries(Engine PUBLIC engine_safemath)
if(DC_OWN_GLDC)
  # our GLdc's headers before kos-ports' copy (same revision, but keep them
  # matched to the library we link)
  target_include_directories(Engine BEFORE PRIVATE ${SRC}/External/GLdc/include)
  target_include_directories(Engine PRIVATE ${SRC}/External/NewRenderer/core)
  target_compile_definitions(Engine PRIVATE DC_NEWRENDERER)
  if(DC_GLDC_SEGMENTED_LISTS AND DC_GLDC_COMPACT_VERTICES)
    target_compile_definitions(Engine PRIVATE DC_GLDC_BRUSH_TRIAL)
  endif()
endif()
# Code is most of the program image (sh-elf-size: 3.5 MB of text), and the
# whole image sits in the 16 MB of RAM. Optimize the engine and game for size
# too, except the per-frame hot paths (rendering, model drawing, sound mixing,
# lighting), which stay at -O2. -DDC_ENGINE_OS=OFF goes back to -O2 everywhere.
option(DC_ENGINE_OS "Optimize engine and game code for size (hot paths stay -O2)" ON)
if(DC_ENGINE_OS)
  target_compile_options(Engine PRIVATE $<$<CONFIG:Release,RelWithDebInfo>:-Os>)
  set(DC_HOT_SOURCES
    ${SRC}/Engine/Rendering/Render.cpp
    ${SRC}/Engine/Models/RenderModel.cpp
    ${SRC}/Engine/Models/RenderModel_View.cpp
    ${SRC}/Engine/Models/RenderModel_Mask.cpp
    ${SRC}/Engine/Graphics/DrawPort_RenderScene.cpp
    ${SRC}/Engine/Graphics/DrawPort_Particles.cpp
    ${SRC}/Engine/Graphics/Gfx_OpenGL.cpp
    ${SRC}/Engine/Graphics/Gfx_wrapper.cpp
    ${SRC}/Engine/Graphics/ShadowMap.cpp
    ${SRC}/Engine/Light/LayerMixer.cpp
    ${SRC}/Engine/Sound/SoundMixer.cpp)
  foreach(f IN LISTS DC_HOT_SOURCES)
    if(EXISTS "${f}")
      set_property(SOURCE "${f}" APPEND PROPERTY COMPILE_OPTIONS -O2)
    endif()
  endforeach()
endif()

add_library(Entities STATIC
  ${GAME_ENTITIES_CPP}
  ${SRC}/Entities/Common/Common.cpp
  ${SRC}/Entities/Common/Debris.cpp
  ${SRC}/Entities/Common/Particles.cpp
  ${SRC}/Entities/Common/Stats.cpp
  ${SRC}/Entities/Common/PathFinding.cpp
  ${SRC}/Entities/Common/HUD.cpp)
add_dependencies(Entities ParseEntities)
# entity logic is big and mostly not hot: optimize it for size to save RAM
target_compile_options(Entities PRIVATE $<$<CONFIG:Release,RelWithDebInfo>:-Os>)

add_library(Game STATIC
  ${SRC}/GameMP/Camera.cpp
  ${SRC}/GameMP/CompMessage.cpp
  ${SRC}/GameMP/CompModels.cpp
  ${SRC}/GameMP/Computer.cpp
  ${SRC}/GameMP/Console.cpp
  ${SRC}/GameMP/Controls.cpp
  ${SRC}/GameMP/Game.cpp
  ${SRC}/GameMP/LCDDrawing.cpp
  ${SRC}/GameMP/LoadingHook.cpp
  ${SRC}/GameMP/Map.cpp
  ${SRC}/GameMP/SessionProperties.cpp
  ${SRC}/GameMP/WEDInterface.cpp)
add_dependencies(Game ParseEntities)
if(DC_ENGINE_OS)
  target_compile_options(Game PRIVATE $<$<CONFIG:Release,RelWithDebInfo>:-Os>)
endif()

file(GLOB SHADER_SRCS "${SRC}/Shaders/*.cpp")
add_library(Shaders STATIC ${SHADER_SRCS})

# all libraries - "cmake --build build --target dc_libs"
add_custom_target(dc_libs DEPENDS Engine Entities Game Shaders)

# ---------------------------------------------------------------------------
# Executable
# ---------------------------------------------------------------------------
add_executable(serioussam
  ${SRC}/SeriousSam/LevelInfo.cpp
  ${SRC}/SeriousSam/CmdLine.cpp
  ${SRC}/SeriousSam/SeriousSam.cpp
  ${SRC}/SeriousSam/VarList.cpp
  ${SRC}/SeriousSam/Credits.cpp
  ${SRC}/SeriousSam/GLSettings.cpp
  ${SRC}/SeriousSam/LCDDrawing.cpp
  ${SRC}/SeriousSam/MainWindow.cpp
  ${SRC}/SeriousSam/Menu.cpp
  ${SRC}/SeriousSam/MenuGadgets.cpp
  ${SRC}/SeriousSam/MenuPrinting.cpp)

# Heap guard: catches buffer overflows, use-after-free and bad frees (see
# DCMemGuard.cpp). Costs ~36 bytes per allocation, a 384 KB quarantine and a
# lot of speed, so it is off by default; turn on with -DDC_HEAPGUARD=ON.
option(DC_HEAPGUARD "Wrap malloc/free/new/delete with corruption checks" OFF)
if(DC_HEAPGUARD)
  target_sources(serioussam PRIVATE ${SRC}/Engine/Base/Dreamcast/DCMemGuard.cpp)
  target_compile_definitions(Engine PRIVATE DC_MEMGUARD)
  target_link_options(serioussam PRIVATE
    -Wl,--wrap=malloc -Wl,--wrap=free -Wl,--wrap=realloc -Wl,--wrap=calloc
    -Wl,--wrap=memalign)
endif()
option(DC_ALLOC_TRACE "Expose allocation events to the Flycast memory harness" OFF)
if(DC_ALLOC_TRACE)
  if(DC_HEAPGUARD)
    message(FATAL_ERROR "DC_ALLOC_TRACE and DC_HEAPGUARD both wrap the heap allocator")
  endif()
  target_sources(serioussam PRIVATE ${SRC}/Engine/Base/Dreamcast/DCAllocTrace.c)
  target_compile_definitions(Engine PRIVATE DC_ALLOC_TRACE)
  target_link_options(serioussam PRIVATE
    -Wl,--wrap=malloc -Wl,--wrap=free -Wl,--wrap=realloc -Wl,--wrap=calloc
    -Wl,--wrap=memalign)
endif()
# Small-block pool (DCSmallPool.c): blocks of 1-64 bytes packed in their own
# pages so they stop splitting the heap's big holes. Built in by default but
# only used with "smallblockpool" in DCOPTS.TXT; off, every call passes
# straight through to the real allocator. It wraps malloc and friends, so it
# can't be combined with the heap guard (which has its own wrappers); with
# the allocation trace, the trace's wrappers call the pool.
option(DC_SMALLPOOL "Build the opt-in small-block pool (smallblockpool switch)" ON)
if(DC_SMALLPOOL AND NOT DC_HEAPGUARD)
  target_sources(serioussam PRIVATE ${SRC}/Engine/Base/Dreamcast/DCSmallPool.c)
  if(DC_ALLOC_TRACE)
    set_source_files_properties(${SRC}/Engine/Base/Dreamcast/DCSmallPool.c
      PROPERTIES COMPILE_DEFINITIONS DC_SMALLPOOL_NO_WRAPPERS)
    set_source_files_properties(${SRC}/Engine/Base/Dreamcast/DCAllocTrace.c
      PROPERTIES COMPILE_DEFINITIONS DC_SMALLPOOL)
  else()
    target_link_options(serioussam PRIVATE
      -Wl,--wrap=malloc -Wl,--wrap=free -Wl,--wrap=realloc -Wl,--wrap=calloc
      -Wl,--wrap=memalign)
  endif()
  target_compile_definitions(Engine PRIVATE DC_SMALLPOOL)
endif()
# The static symbol table references every entity class, shader and
# GAME_Create, which pulls those objects out of the archives. The archives
# reference each other, so let the linker rescan them as a group.
# File IO switches and post-load timing (DCPosix.cpp and DCReadTrace.cpp).
target_link_options(serioussam PRIVATE -Wl,--wrap=fs_read -Wl,--wrap=fs_open
    -Wl,--wrap=fs_close -Wl,--wrap=cdrom_read_sectors_ex)
# 64 KB: the watchdog shows the game thread never uses more than ~20 KB of
# its stack, and Codex's 16 MB runs used 64. Old build folders cached 128;
# that old default is moved to 64 (set another value to keep your own).
set(DC_GAME_STACK_KIB 64 CACHE STRING "Dreamcast game thread stack size in KiB")
if(DC_GAME_STACK_KIB EQUAL 128)
  set(DC_GAME_STACK_KIB 64 CACHE STRING "Dreamcast game thread stack size in KiB" FORCE)
endif()
target_compile_definitions(serioussam PRIVATE DC_GAME_STACK_KIB=${DC_GAME_STACK_KIB})
target_include_directories(serioussam PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/buildinfo)
add_dependencies(serioussam dc_buildinfo)
if(DC_GC_SECTIONS)
  target_link_options(serioussam PRIVATE -Wl,--gc-sections)
endif()
# serioussam.map lists every function and global with its size (in build/)
target_link_options(serioussam PRIVATE -Wl,-Map=serioussam.map)
target_link_libraries(serioussam
  -Wl,--start-group Engine Entities Game Shaders engine_safemath ${DC_NEWRENDERER_LIB} -Wl,--end-group
  ${DC_GL_LIB} m)  # GLdc: External/GLdc (DC_OWN_GLDC) or kos-ports' libGL
