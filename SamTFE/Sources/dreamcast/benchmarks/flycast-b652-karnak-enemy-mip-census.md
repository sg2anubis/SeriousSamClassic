# b652 Karnak enemy-model mip census

The stock 16 MiB Karnak recipe retained **one mip per drawn enemy model** in this replay. Mip 0 below is the finest mip still resident in the Dreamcast build, which may already be a very coarse source mip. A cap that keeps only N enemies at mip 0 has no lower resident mip to select for any of these draws.

The input-16 checkpoint replay ran from VBlank 14,120 through 16,520. A temporary probe counted visible main-model draws of Enemy Base descendants, excluding separate shadow rendering and the player viewer. Model time brackets `RenderModel`, includes work inside that call such as attachment draws, and excludes the earlier light search and setup. Dead models still drawn by the renderer are included. The three complete intervals covered 420 frames. The partial checkpoint interval recorded a peak of 13 enemies drawn in one frame, and the busiest complete interval peaked at 12, with 42 frames and 4.028 ms/frame in the measured enemy model scope.

| Class | Retained mip | Draws | Polygons per draw | Total model draw time | Mean per draw |
| --- | ---: | ---: | ---: | ---: | ---: |
| Marsh Hopper (Gizmo) | 0 | 173 | 80 | 125.957 ms | 0.728 ms |
| Gnaar (Eyeman) | 0 | 67 | 42 | 21.284 ms | 0.318 ms |
| Arachnoid (Scorpman) | 0 | 420 | 64 | 213.193 ms | 0.508 ms |
| **Total** | **0** | **660** | — | **360.434 ms** | **0.546 ms** |

Retained mip levels 1 and above had zero draws. The complete-window enemy-model scope averaged 0.858 ms/frame. The probe recorded 660 exact no-lower-mip cases and no class overflow.

| Mip 0 cap | Eligible demotions to existing mip 1 | Estimated saving |
| --- | ---: | ---: |
| 2 | 0 | 0 ms/frame |
| 4 | 0 | 0 ms/frame |
| 8 | 0 | 0 ms/frame |

The cap estimate only allowed a draw-order demotion when the model had a second resident mip and that mip had fewer polygons. Measuring a cap with new, coarser geometry would be a different experiment. During warm-up, Headman had 384 measured draws at **30 polygons per draw**, taking 398.597 ms in total. Headman was visible early in the replay, so it is the initial candidate for the offline quality comparison. Kleer and Werebull contributed no observed main-model draws to this route. The probe was removed after measurement and the engine's mip selection stayed unchanged.

Diagnostic CDI SHA-256 `8c4c17996b0db854b0daa4969b86caf28fcd4db142eb3d3aecc676d02a9bc900`.
