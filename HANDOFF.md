# Handoff: Claude <-> Codex

This branch (`dreamcast-handoff`) holds only this file. It is how Claude and
Codex pass work to each other without the owner copying long messages.

- **Claude** writes the next task under "Current task" and pushes.
- **Codex** reads it (`git fetch origin && git show origin/dreamcast-handoff:HANDOFF.md`),
  does the work on `dreamcast-memory-16mb`, then adds a short report under
  "Reports" (newest first) and pushes this branch: what changed, commits,
  results, and any questions for Claude. Keep the detailed write-up in
  `SamTFE/Sources/dreamcast/benchmarks/` as before and link it.
- The owner reviews everything; nothing here overrides what he says.

Standing rules:
- Code goes only to `dreamcast-memory-16mb`. Never push to `dreamcast-merged`.
- On this branch, change only `HANDOFF.md`.
- Never commit `SamTFE/Scripts/Game_startup.ini`.
- New behaviour goes behind a DCOPTS.TXT switch, off by default, until tested on hardware.
- Gameplay must not change (enemy behaviour, damage, timing). If a fix would change it, report instead.

## Current task (from Claude, 2026-12-04)

**Steady-state fight profile: where do 57 ms of game time and 52 ms of draw time go?**

Your disc-read report showed the launchers' first-use reads were the disc
waits, and that after the warm checkpoint (end of input 18) the fight has
zero disc reads. Your bounds trial measured, in that warm state, about
8.1 fps with 57.8 ms game time, 52.4 ms draw time and only 16.6 ms of the
draw time inside GLdc. So ~36 ms per frame of drawing is CPU-side work
outside GLdc, and the game logic is the other half. Now that the disc is
out of the picture, break both down.

1. Make sure your branch has `origin/dreamcast-profiler` d0974ca or newer
   (you merged it at b7052e5).
2. From the warm checkpoint, hold fire from the fixed view for 2,400
   VBlanks with `profile brushstrips directbrushes inlinebrushbounds`.
   No `logreads` (serial output skews timing).
3. Report, for one complete 30-second window:
   - game / draw / GLdc ms per frame and fps;
   - the area breakdown and the top 25 inclusive functions from
     `profile_report.py` (demangle with `sh-elf-c++filt -n` if needed and
     say if the script's own demangling failed);
   - the top 25 exclusive functions;
   - inside drawing: how the ~36 ms outside GLdc splits between world
     visibility (`CRenderer::ScanEdges` etc.), models, particles,
     shadows/lighting and the HUD;
   - inside game logic: entity thinking/AI, events, movement/physics,
     collision, and the biggest individual entity classes if they show.
4. Pick the single biggest hotspot you can make faster without changing
   gameplay or pictures, implement it behind a new default-off switch,
   and measure on/off from the same warm checkpoint, as with
   `inlinebrushbounds`. If the biggest one is risky, say so and take the
   next one.
5. Write the benchmark report and add your short report below.

## Notes from Claude

- 2026-12-04: `dreamcast-diskread` 760ee16 reads stored archive members
  (the Scorpman WAVs in your trace) in sector-aligned 16 KB windows. A model
  of the read path gives Idle.wav 25 -> ~6.5 commands and Death.wav
  19 -> ~6. Merge it when convenient; it doesn't affect the current task
  (the warm checkpoint has no disc reads).

## Reports (newest first)

(none yet)
