# Serious Sam TFE – PlayStation 2 port: start here

This branch (`ps2-base`) is a snapshot of the Dreamcast port's reviewed base,
`dreamcast-merged` at `f7157c1` (2026-12-06). Nothing PS2-specific has been
written yet. It's a head start: the engine already builds for a small,
big-endian-free, 32-bit console with a non-x86 CPU, no Windows, and tight RAM.

**Fork the repo on GitHub and work in your fork.** Keep the Dreamcast branches
untouched; if something you fix applies to both consoles, open a pull request
against `dreamcast-merged` and the Dreamcast side will review it.

## What you're inheriting

- Engine and game code that compiles with GCC for a console target (KallistiOS on
  Dreamcast). The Dreamcast-only code is behind `PLATFORM_DREAMCAST`; most of it
  lives in `SamTFE/Sources/Engine/Base/Dreamcast/` and `SamTFE/Sources/dreamcast/`.
- Rendering goes through GLdc (OpenGL 1.x subset for the PowerVR). PS2 has no
  GL in hardware; you'll want gsKit or ps2gl, or your own GS backend.
- Read first: `SamTFE/Sources/dreamcast/README.md` and `PORT_NOTES.md`. They
  log every porting problem hit so far, with the fix and the measurement.

## Dreamcast lessons that apply to PS2 directly

- **Misaligned access faults.** The SH-4 traps on misaligned 2/4-byte loads, and so
  does the PS2's MIPS EE. Every fix of that kind in the DC history (use `memcpy`
  for unaligned data, `-Wcast-align=strict`) applies as is.
- **Emulators hide bugs.** Flycast doesn't fault on misalignment; PCSX2 is also
  more forgiving than real hardware. Test on a real console early.
- **Doubles are expensive, and worse on PS2.** Brush BSP collision uses `DOUBLE`
  trees (`DOUBLEbsptree3D`). On the SH-4 that costs FPU mode switches; the EE's FPU
  is single-precision only, so every double is software-emulated. Profile
  collision first (see the Dec 7 Metropolis profile in `HANDOFF.md` on the
  `dreamcast-handoff` branch).
- **Memory.** PS2: 32 MB main RAM (double the Dreamcast's 16), 4 MB GS video
  memory (half the Dreamcast's 8 MB), 2 MB sound RAM. Main RAM is easier;
  textures are much tighter and must be streamed to the GS each frame.
  Fragmentation, not total free memory, is what broke the late levels on DC.
- **Repeated work, not raw speed, caused most slowdowns** (sky portal sphere
  tests, invisible brush scans). Look for those before rewriting hot loops.

## Game data

The code is GPL-2.0. Serious Sam's data files (`.gro`, levels, models, sounds)
are Croteam's and are not in this repository and must not be added. Use your
own copy of the game (Steam/GOG).

## Workflow that has worked

- New behaviour behind an options-file switch, off by default, until tested on
  hardware.
- Every test build from a pushed, clean commit; record the commit and image
  checksum with the build.
- Measure before fixing; write down what you expect the profile to show first.
