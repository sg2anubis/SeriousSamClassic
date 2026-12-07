# Pyramid touch repeats and marker work on stock 16 MiB

## Method

Normal difficulty on 16 MiB Flycast with `clipsectorbox` and `clipbrushbox` on. The earlier emulator save contains the old executable, so the detailed build recreated the native opening with the same assets. The run captured the first rendered frame with exactly nine live Kleers within 75 m and 6 m vertically of the player on the opening floor at (0.22, 0.01, -223.00). The initial entity IDs were 3157, 3158, 3163, 3164, 3167, 3168, 3173, 3174, and 3181. It restored that checkpoint for 360 simulation ticks with neutral input. This is a fresh nine-Kleer checkpoint and has a different initial entity layout from the prior benchmark.

The window rendered **89 frames in 31.10 emulated seconds**, at 57.88% game speed under the probes. The local diagnostic commit is `e70f3e9`, ELF SHA-256 `1b6a25c9c78734740f7063925b921079269df96430824cc5643ef9a94aa61eb3`. The probes use fixed-size tables that reset logically per simulation tick. The ray, pair, event tables all reported zero overflow. Counts are observed. Times include the overhead of reading the timer and collecting the diagnostic data.

## Brush-only visibility rays

The probe measured the real call from `EnemyBase::IsVisible`, excluding `IsVisibleCheckAll` and weapon rays. It keyed each cast by the six original float words for source and target. It separately tested whether any caster already used those words that tick and whether the same caster had. The same-caster comparison recorded the visibility result and the brush placement generation from the latest matching cast.

| Ray category | Count in 360 ticks | Measured time per rendered frame |
| --- | ---: | ---: |
| All casts from IsVisible | 9,778 | 42.20 ms |
| Exact repeated endpoints, any caster | 5,072 (51.9%) | 22.21 ms |
| Exact repeated endpoints, same caster | 5,072 (51.9%) | 22.21 ms |
| Same caster and unchanged brush placement generation | 5,072 (51.9%) | 22.21 ms |
| Repeats with a different visibility result | 0 | — |

All observed matches were from the same caster. `SetPlacement_internal` recorded **zero** actual brush placement or matrix changes during these 360 ticks, including zero movable-brush changes. This covers the opening encounter. It does not measure a room with an active door or lift. An eventual cache must account for the caster's starting sector links and any other changes that affect traversal. Identical endpoints across casters would not establish identical traversal. The 22.21 ms is time spent in repeat casts, before any lookup and invalidation cost.

## Remaining touch-handler time

The narrower measurement timed 16,909 queued Kleer touch handlers. The table uses scope nesting to exclude child scopes from each parent. The total includes the measured 37.11 ms of rays made inside these touch handlers; the 42.20 ms above includes all brush-only visibility calls in the game window.

| Scope | Calls | Inclusive ms/frame | Exclusive ms/frame |
| --- | ---: | ---: | ---: |
| Kleer touch handler | 16,909 | 91.05 | 3.90 |
| CheckTouchForPathFinding | 16,899 | 87.15 | 2.94 |
| StartPathFinding | 8,614 | 47.10 | 0.54 |
| FindClosestMarker | 17,228 | 46.56 | 46.56 |
| CastRay inside a Kleer touch | 8,614 | 37.11 | 37.11 |
| SetDesiredMovement inside that touch | 0 | 0.00 | 0.00 |
| Queue traversal and cleanup, all receiving classes | 1,438 queue flushes | 112.90 including all handlers | 0.63 |

Of the **53.94 ms/frame** remaining after rays, **46.56 ms/frame** was `FindClosestMarker`. Each measured `StartPathFinding` called it twice to look up source and destination markers. Queue overhead is measured for the whole engine's touches and other events combined and is outside the per-handler total.

## Kleer-to-Kleer contact multiplicity

Of 16,909 Kleer touch handlers, **13,802** had another Kleer as the counterpart. Those crossed **6,252 distinct unordered pair-tick instances**, or **2.21 delivered touches per pair-tick**. The maximum was four.

| Touches between a pair in one tick | Pair-tick instances |
| --- | ---: |
| 2 | 5,603 |
| 4 | 649 |

There were **1,298 same-direction repeats**, 9.4% of all cross-Kleer touches. The much larger unordered repeat count of 7,550 includes the normal notification to the other entity. The probe did not compare the collision plane or event payload, so same pair and direction do not establish interchangeable touch events.

A separate native checkpoint with twelve active Kleers at the start served as a confirmation. It recorded 5,521 same-caster repeat rays out of 11,345 (48.7%), zero visibility disagreements, zero brush placement changes, and 52.08 ms/frame in the marker helper. It is a second encounter sample and is excluded from the nine-Kleer tables.

No cache, event reduction, weapon residency change or production default was added. The [combined brush speed report](brush-box-stock16-probes-off.md) covers the separate stock-RAM FPS/game-speed request.
