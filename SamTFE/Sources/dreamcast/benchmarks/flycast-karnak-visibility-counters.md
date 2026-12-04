# Karnak visibility phases and batched scanline counters

Stock 16 MiB Flycast, Normal, fast GD-ROM, Release SH-4 build with compact segmented GLdc and a 48 KiB game stack. The CDI SHA-256 was `466b92b3b26f1315d5abc9ed4562be279803813844805482d13a364dadb51091`. The disc uses the campaign native-texture archive. `profile`, `brushstrips`, `directbrushes`, `inlinebrushbounds` and `reuseindexeddefaults` were on. The test replayed Karnak inputs 1–18 with `please god` and `please giveall`, saved slot 9, and held fire for 3,600 VBlanks from the same restored slot in each arm.

`batchscancounters` is off by default. It updates the render profile and frame statistics once per scanline attempt. A scan interrupted by a portal counts the visited edges through the portal edge before the attempt returns. The following attempt starts counting from the beginning, as it did before. A scan with invalid sentinels still visits zero edges. The renderer retains the same edge order, geometry, surface-stack decisions, span generation and portal behavior. The trial allocates zero heap bytes. The test ELF grew by 3,336 bytes of text and 160 bytes of BSS across the trial and its extra phase probes.

The frame statistics counter stores a float. The candidate falls back to one increment per edge near the precision limit for unit increments. A host check exercised every possible stopping edge for scanlines of up to 512 edges, including starts at the precision boundary. Results matched for 395,525 batched cases and 263,680 fallback cases.


## Visibility costs

The scoped runs used `profilephases`. The timers are inclusive. In particular, `ScanOneLine` calls `AddPolygonToSurfaceStack`, and `ScanEdges` can call `PassPortal` and repeat a scanline. The table uses every complete timing report during each 3,600-VBlank replay. The per-scan and per-insertion probes add observable overhead, so the second pair disables them.

| Visibility scope | Off ms/frame | On ms/frame |
| --- | ---: | ---: |
| World visibility | 17.217 | 16.584 |
| `ScanEdges` | 14.764 | 14.132 |
| `ScanOneLine` | 12.121 | 11.473 |
| `AddPolygonToSurfaceStack` | 4.461 | 4.374 |
| Step and resort | 0.967 | 0.971 |
| Add active edges | 0.100 | 0.101 |
| Remove active edges | 0.121 | 0.119 |
| Pass through portals | 0.539 | 0.527 |

Scanline traversal was the largest nested scope and improved by 0.648 ms/frame (5.3%). The scanline scope exclusive of the measured surface-stack calls was 7.660 → 7.099 ms/frame.

## Matched replays

| Phase probes | Counters | Frames | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Heap headroom |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| On | Original | 281 | 5.562 | 116.283 | 51.951 | 11.811 | 220 KiB |
| On | Batched | 284 | 5.649 | 114.497 | 51.327 | 11.774 | 220 KiB |
| Off | Original | 302 | 6.006 | 107.681 | 45.926 | 11.876 | 220 KiB |
| Off | Batched | 307 | 6.083 | 106.237 | 45.296 | 11.814 | 220 KiB |

With the phase probes off, draw time fell by 0.630 ms/frame and measured FPS rose by 1.3%. Game time varies with the encounter and the rendered-frame average. The change acts only on rendering statistics. All four runs peaked at a sampled heap break of `0x8cfb9000`, 220 KiB below `0x8cff0000`. The player tick, position and health matched at all 115 common simulation sequences in each pair. Full entity fingerprints matched at 26 of 115 sequences with the probes active and at 31 of 115 without the probes. VBlank samples can land mid-tick, so those fingerprints do not establish identical enemy trajectories.

With the trigger released and the view paused, the captures verified a fixed camera and simulation tick. Every pixel matched across all three 640×480 images, captured with batching on, off, and on again.

| Original | Batched |
| --- | --- |
| ![Original counters](karnak-visibility-counters-off.png) | ![Batched counters](karnak-visibility-counters-on.png) |

The trial remains opt-in. The test used Flycast.
