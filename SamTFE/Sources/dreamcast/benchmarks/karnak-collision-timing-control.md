# Karnak collision timing-only replay control

This test checks whether the existing Flycast replay can distinguish actual collision behavior changes from changes in processing time. It is a diagnostic and is outside player builds.

## Method

- Reused the previous reusebrushclip review's stock 16 MiB Flycast fixture, scene setup, save state slot, video-frame-based fire schedule, and player/entity/physics probes. The replay restores the same checkpoint for each 2,400-VBlank measurement window.
- Relinked the previous experiment from its original archives and recompiled only `WorldCollision.cpp` with the same safe-math flags. The collision optimization stayed disabled in all three arms.
- A test-only, zero-initialized flag makes `ClipMoveToBrushes` wait for five microseconds on each invocation, using the SH-4 guest timer. The replay toggles the flag off/on/off after each checkpoint restore. The branch under test does not change any of the collision decisions or data.
- Compared player state, living entities' health, entity-state hashes, and collision work counters using shared game sequence numbers.
- The three arms use the same binary and assets. No retail CDI was created.

## Results

| Comparison | Shared sequences | Player mismatches | Living health mismatches | Entity-state mismatches | Reported clips |
| --- | ---: | ---: | ---: | ---: | ---: |
| Off baseline vs off repeat | 238 | 0 | 0 | 0 | 20,299 vs 20,299 |
| Off baseline vs 5 µs wait | 60 | 0 | 0 | 48 | 20,299 vs 20,308 |

The off arms sampled the same sequence range, 681–1401. The delayed arm sampled a different set in the range 681–1400. Its first shared entity-state mismatch was sequence 681. Each of the reported collision-counter windows in the two off arms matched exactly. The delay changed the last two counter windows.

The replay fails the gameplay parity gate under a timing-only change. The data do not show a health or player-state difference at the 60 common samples. This test establishes that the old replay can report entity-state divergence from timing alone. It does not adjudicate the earlier reusebrushclip damage divergence.

The next replay should record the actual `CPlayerAction` packets immediately before `CPlayerTarget::ApplyActionPacket` in the authoritative game-stream tick. Replay the same packet for each player at that same simulation sequence and capture checksums after each completed authoritative tick. Run the same off/on/off timing control on that replay before using it for optimization parity.
