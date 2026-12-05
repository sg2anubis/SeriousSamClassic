# Project status (for a fresh Claude chat) - updated 2026-12-05 19:00

**Current work, priorities and pass criteria live on Codex's board:**
[DREAMCAST_BOARD.md](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/DREAMCAST_BOARD.md)
(branch `dreamcast-memory-16mb`). Read it first, then HANDOFF.md (Claude <-> Codex tasks and
detailed reports), then answer the owner. This file only keeps what doesn't change often.
Big-picture roadmap, Future ideas and VMU plans: the whiteboard
https://claude.ai/artifact/NwrQDpVwQuZUYVEgXqu7FK (slug b1b884fd-9bca-418e-bb8a-bb5754932836).

Goal now (owner, 2026-12-05): one known **stable** build that finishes the campaign on a
retail 16 MB Dreamcast. After the board's list is done: more fixing and making it look better.

## Repo and branches (github.com/sg2anubis/SeriousSamClassic)
- `dreamcast-merged`: shared nightly (b652 = 86d8020; now c8bdf7f). Claude pushes here
  only when a merge is agreed, and tells the owner what went in.
- `dreamcast-memory-16mb`: Codex's branch (code + the board). `dreamcast-handoff`: this
  file + HANDOFF.md. `dreamcast-vmu`: the VMU chat's branch.
- Not merged yet: `dreamcast-fpscr` (FPSCR fix, passed on retail; owner decides the merge
  with Codex). Retired: `dreamcast-collision` (`reusebrushclip`, no gain - kept as a record).
- Never commit `SamTFE/Scripts/Game_startup.ini`.
- Owner builds in VS Code + DreamSDK (GCC 13.2), tests in Flycast and on a stock retail
  Dreamcast with burned CD-Rs (~36 blanks; burn slow + verify). No Broadband Adapter for a
  while. New CDI packaging is paused until the owner says.

## Decisions and rules
- Speed work behind default-off DCOPTS switches until tested on hardware.
- No gameplay or default-look changes without the owner's yes. Code/handoff work: go
  ahead, report after.
- Claude owns collision/big-fight speed; it's parked until replays are tied to game ticks
  (see lessons). Codex owns memory, models, disc and the retail crash list.
- Owner uses Gemini/Google for research only; ideas get checked by Claude/Codex first.
- Release later: separate clean repo, GPL, never ship game data. Music is silent for now.

## Lessons worth keeping
- KOS 2.2.2 starts new threads with FPSCR = 0. On a real SH-4 denormal ops then trap and
  KOS skips the instruction (in a delay slot that drops the branch): the Karnak launcher
  crash. Flycast never traps. Only the game thread needed the fix (build is SINGLE_THREADED).
- Flycast parity checks with input tapes are timing-sensitive: `-O3` and `reusebrushclip`
  both changed fight outcomes though neither should change logic. Judge gameplay parity
  only with playback tied to simulation ticks.
- WorldCollision.cpp and other `engine_safemath` files are `-fno-fast-math` but GCC still
  fuses multiply-adds (`fmac`, 221 in that file); code moves can change rounding in theory.
- Big fights are ~7 fps in Flycast: collision ~27-38 ms/frame, spread thin (no single fix).
- Hardware loads (Dec 4): Karnak 9:40 -> 6:17 with the prepared archive; Flycast 470 -> 171 s.
- Retail-only failures so far: SH-4 alignment, FPSCR traps, archive/ZIP read errors,
  fragmentation OOM. Flycast passing is not enough; retail photos of the full crash screen.
