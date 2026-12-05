# Project status (for a fresh Claude chat) - updated 2026-12-05 14:30

Read this, then HANDOFF.md (Codex's queue and reports), then answer the owner.

## Repo and branches (github.com/sg2anubis/SeriousSamClassic)
- `dreamcast-merged`: shared nightly. b652 = 86d8020; now c8bdf7f (b652 + disc-script fixes only).
  Owner trusts Claude to push here when a merge is agreed; tell him what went in.
- `dreamcast-memory-16mb`: Codex's branch (he pushes only there).
- `dreamcast-vmu`: the VMU chat's branch. `dreamcast-handoff`: this file + HANDOFF.md.
- Claude's branches (all merged into b652): dreamcast-overnight, -defaults,
  -diskread, -adpcm, -profiler, -sqrt. `dreamcast-nightly-staging` = b652.
  Not merged yet: `dreamcast-fpscr` (FPSCR fix; passed on retail 2026-12-05; owner is
  deciding the merge with Codex first - don't merge until he says).
- Never commit `SamTFE/Scripts/Game_startup.ini` (`git checkout -- SamTFE\Scripts\Game_startup.ini`).
- Owner builds in VS Code + DreamSDK (GCC 13.2), tests in Flycast and on a real Dreamcast.

## Latest (2026-12-05): the Karnak launcher crash is fixed on retail
- Cause: KallistiOS 2.2.2 starts new threads with FPSCR = 0 (fixed upstream fcfa7d86).
  The game thread ran with DN clear; denormal float ops trap on a real SH-4 only, and
  KOS's handler skips the instruction (in a delay slot that drops the branch). Codex's
  audit found a Length tail jump with float math in its slot that can fall into a
  projection constructor writing +3E38f to saved R8. Flycast never traps.
- Fix: game thread takes main's FPSCR 00040000 (`dreamcast-fpscr` 19d5757, merged into
  dreamcast-memory-16mb 9eb303d). `kosfpscr` in DCOPTS.TXT restores the old 0. Crash
  screen row 17 + log count FPU traps.
- **Retail pass:** owner burned Codex's `SSTFEDC_12_03_26_FPSCR.cdi` (Dec 3 build + only
  the FPSCR fix) and ran the full route (Tommy Gun -> Grenade -> Rocket Launcher, move)
  with no crash. Stop Game result not recorded. The unfixed Dec 3 disc reproduced the
  crash the same morning (control).
- Two b652-FPSCR burns failed (one "Chunk ID validation failed" mid-load, one no boot):
  looks like burn/media trouble, not code. ~36 blank CD-Rs (owner bought 25 more, 2026-12-05); burn slowest + verify.
  No Broadband Adapter for a while (owner, 2026-12-05): test builds stay on burned CD-Rs.
- Waiting on the owner's look (default-look changes need his yes), all in Codex's
  `work/` folders with screenshots: native 64x64 VQ launcher textures (switch time
  ~2.1-2.2 s -> ~1.5 s in Flycast, minor detail loss); higher-poly rocket launcher
  housing (198 -> 358 tris, ~25.00 -> 24.86 FPS, +15 KiB).
- Overnight campaign and R8 probe discs: still paused; likely unneeded now.
- Thread audit (Claude, 14:30): only the game thread needed the FPSCR fix. Build is
  SINGLE_THREADED (timer/sound run on it); log/watchdog/profiler threads do no gameplay
  float math; GameAgent stubbed.
- HANDOFF current task for Codex: one test disc + checklist for the next burn (FPSCR +
  trimmenumemory warm route + Stop Game), then measure reusebrushclip. BBA work dropped.
- `reusebrushclip` (dreamcast-collision 4df3bcd) retired: Codex measured no speedup and a
  health divergence at seq 761. fmac codegen in WorldCollision.cpp ruled out (SH-4 GCC 13
  compile). Codex to run a timing-only control (HANDOFF 2): if it also diverges, parity
  checks need a tick-locked method before more collision trials.
- Owner uses Gemini for research/brainstorming only, never the codebase; Gemini ideas
  get checked by Codex/Claude first (back-burner list in HANDOFF.md).

## Earlier: hardware test of b652 (2026-12-04)
- Disc A: `.\SamTFE\Sources\dreamcast\make_disc.cmd -Nightly` (trials off).
- Disc B: `... -Nightly -Prepared` (ADPCM sounds, 8-bit model frames, VQ/PAL8
  textures on all levels via --native-textures + pvrtex, and 7 speed trials on:
  brushstrips directbrushes inlinebrushbounds reuseindexeddefaults
  packedbitmapblur fusemodelpack batchscancounters). -NoTrials turns them off.
  The PowerShell part of -Prepared is untested.
- Checks: stopwatch Hatshepsut/Karnak loads; first rocket/grenade launcher switch;
  same Karnak fight A vs B; VMU (level change hang, secret/message/death screens,
  pause screen, save icons); disc B sounds/walls; log lines
  `saved SSAMTFE.SAV ... in N ms` (VMU write stall) and looping-sound clicks;
  `echo $KOS_SH4_PRECISION` should be -m4-single.
- After testing: owner tells Codex to do "Tonight's overnight task" in HANDOFF.md.

## Hardware results, night of 2026-12-04 (stock retail Dreamcast, burned CD-R)
- Loads, A vs B (prepared): Hatshepsut 5:27 -> 4:48; Karnak (fresh boot) 9:40 -> 6:17.
- Crash 1: Hatshepsut -> quit -> Custom Level Karnak = OOM at "loading entities 75%"
  (fragmentation: 1.26 MB free, largest chunk ~6.5 KB). Codex fix: `trimmenumemory`
  (3ad8ce3, default off) works in Flycast; hardware result not confirmed yet.
- Crash 2 (100% on hardware, never in Flycast): Karnak, select grenade launcher (models
  load on demand, weaponcachepressure release runs), move -> bad read 7f61b56a in
  CPlayer::ApplyAction. Proven: the saved R8 slot in ActiveActions' frame is overwritten
  with 7f61b1e6 (= +3E38f, UpperLimit float sentinel) AFTER SetDesiredTranslation and
  before ActiveActions returns. Ruled out: stack/heap collision (game thread has its own
  48 KiB stack, 25 KiB used), FPSCR.SZ restore drift. Codex's v3 probe disc crashed on
  hardware from its own delay-slot bug (fixed in 0e4905f, not rebuilt/verified yet): DON'T
  burn until he verifies a v4 image. Separate unphotographed crash on Stop Game (v2 disc).
- **Likely cause (2026-12-05, Claude, static analysis):** KOS 2.2.2 gives new threads
  FPSCR = 0 (fixed upstream fcfa7d86); our game thread therefore runs with DN clear (photo
  FPSCR 0000007c). Denormal float ops trap on real SH-4 only; KOS skips the instruction,
  and in a delay slot that drops the branch. Fix on `dreamcast-fpscr` (19d5757): game
  thread takes main's FPSCR 00040000; `kosfpscr` switch restores the old 0; FPU-trap
  counter on the crash screen + log. Not built or hardware-tested yet; Codex asked to
  check the ELF (HANDOFF). Merge into dreamcast-merged after a hardware pass.
- Owner has ~36 blank CD-Rs (was ~13 on 2026-12-04): burn at 4x with verify.
- make_disc: pvrtex DLL PATH fix + `-Options "..."` for extra DCOPTS (c8bdf7f on merged).
- Waiting on owner: look at Headman/Kleer low-detail model pictures (Codex queue item 7).

## Flycast results so far (not hardware)
- Karnak load 470 s -> 171 s (whole-sector disc reads + prepared archive);
  Dunes 77 -> 62 s; first launcher switch freeze 3.6 s -> 0.3 s.
- Drawing -34% with the 7 trials (pixel-identical); ~40 fps average moving
  around Karnak; big fights still ~7 fps: collision (~27-38 ms/frame) spread
  thin; Gizmo slide cap tried and dropped (slower, changed timing).
- Fire texture filter was the hidden 10.7 ms of "model" time (fixed by packedbitmapblur).
- Regression found and fixed: 16 KB stdio buffer on loose /cd files made .wld loads slow (removed, 960cbdb).

## Decisions and rules
- Speed work behind default-off DCOPTS switches until tested on hardware.
- No gameplay or default-look changes without the owner's yes (e.g. Gizmo cap,
  enemy detail cap, new LOD models). Code/handoff work: go ahead, report after.
- Claude code changes unpaused after the FPSCR retail pass (2026-12-05).
- Alpha polish (later): NETRICSA on the pad + weapon wheel (controls plan on the
  roadmap), VMU ideas section, hide-HUD option, rumble pack.
- Goals: online play later (BBA, DreamPi, maybe PC crossplay). Broadband Adapter
  (and dcload-ip testing) postponed: owner won't be getting one for a while.
- Music is currently silent (no OGG decoder); CD audio tracks are the plan.
- Release later: separate clean repo, GPL, never ship game data.

## Roadmap whiteboard
https://claude.ai/artifact/NwrQDpVwQuZUYVEgXqu7FK (slug b1b884fd-9bca-418e-bb8a-bb5754932836)

## Research (2026-12-04)
JiltedValkyrie's Halo Dreamcast port notes (github.com/JiltedValkyrie/dc-forerunner):
loading-screen redraw throttle (ours is 200 ms + map), never -m4-single-only,
SH4ZAM for maths, -O3 on hot files, VMU writes stall 1.3-1.7 s, ADPCM loops
must end in silence, cap full-detail enemies, LOD tools. All in Codex's queue.
