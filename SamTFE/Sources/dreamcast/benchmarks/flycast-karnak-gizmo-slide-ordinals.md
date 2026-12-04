# Karnak Marsh Hopper model-slide ordinals

This was a stock 16 MiB Flycast measurement of the existing movement policy. A temporary probe recorded each model slide that reached the recursion call in `CMovableEntity::TryToMove`, starting a fresh ordinal for each movement chain. Brush slides leave that ordinal unchanged. It timed direct `CWorld::ClipMove` calls in the child attempt and in the same-entity work below the first later-model-slide branch. The subtree column counts each call once. Separate stair probes are outside the direct scope.

The input-16 checkpoint replay ran from VBlank 14,747 to 17,147. It used the preceding mover audit's no-fire warm-up and short fire bursts. The first interval after restore includes the end of warm-up, so the complete replay totals start with the interval ending at 15,920. Peak heap break was 0x8cfb5000, leaving 236 KiB against 0x8cff0000.

| Interval ends at VBlank | Frames | First model slides | Second or later | Later child clip ms | Full cutoff subtree clip ms | All world clip ms |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 15,320, partial | 115 | 793 | 505 | 125.203 | 138.312 | 1,927.513 |
| 15,920 | 134 | 251 | 207 | 50.171 | 56.137 | 761.856 |
| 16,516 | 190 | 70 | 54 | 13.249 | 18.304 | 187.593 |
| 17,116 | 195 | 67 | 52 | 12.765 | 17.549 | 182.704 |
| Complete-window total | 519 | 388 | 313 | 76.185 | 91.990 | 1,132.153 |

Later slides were **44.7%** of Marsh Hopper model slides in the complete windows. Their direct clips took **6.7%** of all measured world clip time, and the cutoff subtree accounted for **8.1%**. That subtree cost 0.177 ms/frame over the complete windows and 0.419 ms/frame in the busiest complete window, where total game time was 19.6 ms/frame. Including the partial 115-frame observation would overstate the sustained replay result, but it shows the dense early work reached **1.203 ms/frame** in the targeted subtree. This is enough clip work to warrant a default-off A/B trial, with the timing and contact trade-off measured separately.

The counting build made no movement changes. CDI SHA-256 `260913add6a05f9bc08311392b47ccb0e037f8b9a4cb5909296fb6604943f4b8`.
