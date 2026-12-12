# Metropolis static brush sector rejection

Stock 16 MiB Flycast, Normal, Reios, fast disc reads, a single render thread and the Makeover assets and settings. The game continued from its native VMU checkpoint and reached the Kleer alley through the level's doors and pickups with normal collision. God mode protected the test player so deaths did not interrupt timing. The first attempt stalled in the Flycast host at the first gate while saving. With single-threaded rendering enabled in Flycast's configuration, the retry saved successfully and passed the gate. These are emulator performance figures.

The test executable used the Makeover profiling source at local `7b9951a`, with Claude's `clipsectorbox` patch and diagnostic counters. Its SHA-256 is `11cdb21f883487fb87ae02fb6849b63656db9acf7b23a0e1ae2fffcc386c57e5`. The settings and ELF were identical between arms. Because Flycast state includes linked program addresses, the older profiling build's state could not be loaded into this ELF. Each scene was recreated and saved once in this build. The entrance save was near (532.38, 0.00, −18.04) with two Kleers within 2 m and several Headmen. The bend save was near (552.62, 0.00, −35.59) with four active Kleers within 67 m and other enemies in the alley. The harness recorded 480 `CPlayerAction` packets, restored the same save, then replayed the same packets by simulation sequence for the on and repeated-off runs.

The switch uses the absolute box of a static non-zoning sector before computing movement projections and testing individual polygons. Its box encloses the polygons and the contact test uses the same boundary rule. Movable brushes, zoning sectors and the traversal order are preserved. The code stays opt-in on the memory branch. [Sector switch commit](https://github.com/sg2anubis/SeriousSamClassic/commit/b406838868c1f1dc777bea3cfbb4e255bb8cefe5)

## Matched action tape with collision profiling

Frame rate, game speed and growth room span all 480 ticks. Timing columns use complete ten-second report windows within each arm. Times are per displayed frame. A single frame can contain several simulation ticks. The full-world checksum at every simulation tick and the detailed loop counters add overhead. Use the separate reduced-instrumentation replay below for observed FPS in the saved bend with the profiling probes off.

| Scene / arm | FPS | Game speed | Game logic ms | Draw ms | Clip ms | Brush clip ms | Projection prep ms | Minimum growth room |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| control / off | 1.92 | 48.6% | 417.6 | 101.7 | 110.25 | 104.12 | 35.85 | 2,748 KiB |
| control / on | 2.19 | 55.2% | 351.1 | 96.5 | 45.91 | 39.91 | 4.84 | 2,748 KiB |
| control / off repeat | 1.92 | 48.6% | 417.6 | 101.7 | 110.30 | 104.17 | 35.67 | 2,748 KiB |
| bend / off | 1.47 | 37.0% | 569.4 | 111.7 | 250.34 | 240.47 | 81.97 | 2,708 KiB |
| bend / on | 1.95 | 49.3% | 400.6 | 121.9 | 80.88 | 70.73 | 3.05 | 2,708 KiB |
| bend / off repeat | 1.47 | 37.0% | 569.8 | 111.6 | 250.37 | 240.47 | 81.82 | 2,708 KiB |

Both control and bend had identical full-world synchronization checksums at all 480 matched ticks across off, on and repeat-off. The final player position and health words matched exactly in each scene. These checks cover authoritative entity placements and movement state. The sampled health comparison is described separately below.

## Work per clip move and timed subphases

Sector totals count each active sector visit. Polygon totals count its resident polygon entries, before culling, and may include passable polygons. Bounding-box tests count only entered tests, and hits count positive bounding-box results. The non-zoning skip counter covers static sectors rejected by the trial. The snapshot counters combine zoning and non-zoning sector visits in the total. Times use the same complete windows as the main table. BSP rows measure double-coordinate tree entry calls over the whole game thread. These timers overlap parent phases and should not be summed to obtain total game time.

| Activity | Entrance off | Entrance on | Bend off | Bend on |
| --- | ---: | ---: | ---: | ---: |
| Sector visits | 41.41 | 41.72 | 62.37 | 62.36 |
| Sector polygon entries | 343.49 | 344.97 | 471.43 | 472.12 |
| Non-zoning box tests | 296.37 | 16.50 | 432.19 | 6.20 |
| Non-zoning box hits | 1.03 | 1.07 | 0.13 | 0.11 |
| Zoning box tests | 8.32 | 8.25 | 1.72 | 1.73 |
| Zoning box hits | 1.48 | 1.48 | 0.26 | 0.25 |
| Non-zoning sectors skipped | 0.00 | 36.90 | 0.00 | 60.32 |
| Polygon entries in skipped sectors | 0.00 | 281.76 | 0.00 | 426.46 |
| Projection preparations | 42.12 | 5.54 | 62.57 | 2.25 |
| BSP sphere queries | 3.26 | 3.30 | 1.44 | 1.40 |
| BSP box queries | 0.08 | 0.10 | 0.15 | 0.14 |
| BSP line queries | 0.68 | 0.68 | 0.56 | 0.56 |
| Closest-marker searches | 0.21 | 0.21 | 0.04 | 0.05 |
| Non-zoning clip, ms/frame | 24.60 | 5.32 | 54.67 | 1.20 |
| Zoning clip, ms/frame | 4.98 | 4.80 | 1.31 | 1.77 |
| BSP sphere, ms/frame | 1.78 | 1.79 | 1.59 | 1.57 |
| BSP box, ms/frame | 0.19 | 0.26 | 0.47 | 0.45 |
| BSP line, ms/frame | 0.54 | 0.53 | 0.91 | 0.94 |
| Closest-marker scan, ms/frame | 2.42 | 2.34 | 1.43 | 1.50 |

At the bend, the switch rejected about 60 of 62 sector visits per clip move and cut non-zoning polygon bounding-box checks from 432.19 to 6.20 per clip. Measured total clip time fell 67.7%. Marker scans and the BSP tests were comparatively small. The biggest measured reduction came from avoiding the per-sector projection setup and polygon scans.

## Bend with profiling disabled

The same bend save was restored for each arm. The controller remained neutral while the fight ran for 480 game ticks. The sampling profiler, per-phase counters and per-tick checksum were off for these speed figures. Frame count and game speed come from the full 480 ticks. Game and draw time are approximate averages of complete timing windows, displayed separately from the full-run FPS.

| Switch | Frames | FPS | Game speed | Game logic ms/frame | Draw ms/frame | Minimum growth room |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Off | 95 | 2.79 | 70.6% | 272.6 | 73.1 | 2,716 KiB |
| On | 141 | 5.92 | 100.8% | 90.2 | 71.5 | 2,716 KiB |
| Off repeat | 95 | 2.80 | 70.6% | 272.5 | 73.1 | 2,716 KiB |

The switch restored full simulation speed in this Flycast scene and more than doubled its frame rate. The scene remained below the 20 FPS retail milestone. All three arms ended at the same player position and health.

The matched entrance save SHA-256 was `e252a4dcdc154480d8d8d1f18cb9d3a6c5b4180dd36de0ce6f11b7d0f60fe0ea`. The bend and neutral replay save SHA-256 was `f464597e5da893d4402f132d89552d8d7a0d4c17454a820ff7279b01d471ee6c`.

## Damage verification

The first health sampler read RAM asynchronously and occasionally caught deaths or hit updates partway through a simulation tick. The repeated-off run showed the same sampling problem. A follow-up from the same bend state retained the recorded action tape and compared health only when the engine's completed-tick marker and session sequence agreed before and after the RAM read. The candidate and repeated-off comparisons each had 90 matching completed-tick health snapshots with zero mismatches. Full-world checksums and final player position and health also matched over all 480 ticks in all three follow-up arms. This verifies sampled enemy damage and movement on the test route, with the health sampler covering 90 of 480 ticks per comparison.
