# Karnak world-collision budget and zoning scan

Stock 16 MiB Flycast, Normal, fast GD-ROM, campaign texture archive, CDI SHA-256 `d007c16d208c95c6a31bf35d90126ebe4e6dfc1479bd162edd394e1148ce6b12`. Both switches positions used the same input-16 checkpoint after a no-fire movement warm-up. The 2,400-VBlank test held fire for short bursts after the first 720 VBlanks. The seven combined speed trials and `snapshotbrushbounds` were on throughout. This checkpoint caught a heavier first window than the earlier 62.5 ms game window.

## Collision breakdown

These are elapsed milliseconds per rendered frame in the control. The replay mean weights the three complete timing records by rendered frames. The busy record spans VBlanks 14,860–15,476 and 26 rendered frames.

| Scope | Replay mean | Busy first record |
| --- | ---: | ---: |
| Game | 44.107 | 354.8 |
| Mover updates | 39.205 | 333.566 |
| `TryToMove`, including nested attempts | 30.640 | 278.010 |
| World collision | 27.443 | 250.590 |
| Brush collisions | 21.484 | 187.729 |
| Zoning sectors | 8.813 | 67.630 |
| Non-zoning sectors | 4.549 | 44.093 |
| Model collision path | 5.684 | 60.339 |
| Individual model tests | 2.957 | 31.916 |
| Model narrow phase | 0.850 | 9.190 |
| Projection and sphere preparation | 5.303 | 49.674 |
| Near-polygon cache rebuild | 0.105 | 0.890 |
| Collision grid queries | 1.349 | 13.758 |
| Collision grid moves | 0.281 | 2.370 |

The scopes overlap. Model tests and grid queries run within model collision, and projection preparation spans model and brush paths. Grid moves track entity placement updates separately. `TryToMove` includes world collision and the movement decisions around it. Zoning was the largest measured brush subphase in both windows.

The busy interval counted **130 mover passes, 4,048 mover visits, 14,451 move attempts, 8,361 attempts entering with a partially consumed retry budget, and 16,338 world clips**. The enabled arm's corresponding counts were identical. That interval averaged 31.1 mover visits and 125.7 clips per mover pass. Across the complete control records, the counts were 508 passes, 6,648 mover visits and 23,506 clips (13.1 visits and 46.3 clips per pass). Passes include prediction and mover visits include entities re-added during a pass.

## Trial

`inlinezoningbounds` captures the immutable move bounds at sector entry and uses the explicit three-axis contact test already used for non-zoning brushes. The order of cached polygons and sectors, passable handling, portal enrollment and narrow-phase math remain shared. It allocates zero heap bytes. A host comparison of the original box loop and the trial matched all 262,144 decisions, including 32,542 contacts.

| Measurement | Trial | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Zoning ms/frame |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Probes and sampler on | Off | 11.846 | 44.107 | 27.948 | 9.215 | 8.813 |
| Probes and sampler on | On | 11.761 | 44.155 | 28.403 | 9.424 | 8.629 |
| Probes and sampler off | Off | 13.200 | 37.902 | 24.201 | 9.275 | |
| Probes and sampler off | On | 13.348 | 37.574 | 24.025 | 9.208 | |

Zoning time fell by 0.184 ms/frame (2.1%) in the probed mean. In the busy pair with identical work counts it fell from 67.630 to 67.476 ms/frame, with game time falling from 354.8 to 354.5 ms/frame. The unprofiled replay observed a 0.328 ms/frame game-time drop and a 1.1% FPS rise. The overall gain is small and the switch stays off by default.

All four arms retained **224 KiB** to the stock heap ceiling. Player state and tick matched in 94/94 probed and 107/107 unprofiled common samples. Living-entity health signatures matched in 76/94 and 104/107, respectively. Sampled enemy poses and arm-end sequences diverged. VBlank sampling can capture partially processed ticks, so the replay comparison provides a spot check. The identical host contacts and unchanged collision order are the exact checks for this trial.
