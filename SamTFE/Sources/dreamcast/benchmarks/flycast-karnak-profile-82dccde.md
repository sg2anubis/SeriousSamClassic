# Karnak sampling profile on stock Dreamcast RAM

This was a separate Flycast run of Karnak on Normal with 16 MiB of system RAM. The continuous campaign is paused in Dunes as recorded in the [campaign benchmark](flycast-campaign-2df13e6.md). The test used the README campaign disc recipe, Flycast's Fast GD-ROM option, and Karnak's `flatshadows weaponcachepressure` overrides. The only new disc option was `profile`. The test entered Karnak from New Game and issued `please god` and `please giveall` after loading.

- Source `82dccde08edec6234dbf8b9ebeeb0f979eb2c517` from `dreamcast-profiler`.
- Release build with a 48 KiB game stack and compact, segmented GLdc. `DC_PROFILE=OFF` disabled the older engine timers while the new sampler was active.
- CDI SHA-256 `0403525be25b0ef49fe36acabf2f9f865bb6f861cbaea392dbb11a745c41ad17`.
- Matching ELF SHA-256 `57347b9181fb7f54ded1862968102cbe5edbf946b44ce708197a9e2df8eb3345`.

The figures below are shares of all samples in the selected windows, including blocked samples. `profile_report.py` groups the reported PCs by function using the disc's matching ELF. Each window reports up to 40 PCs, so a function with scattered samples can rank lower. Positions in the trace use guest VBlanks. Menu and mixed load/gameplay windows were excluded. Flycast timings and sample rates characterize this emulated run.

## Level load

Karnak began loading at VBlank 6,212, reached world-ready at 32,099 and drew its first gameplay frame at 34,388. That is 431.5 s to world-ready and 469.6 s to first gameplay at 60 VBlanks per second. The minimum heap-ceiling headroom through the first frame was 1,336 KiB against KOS's `0x8cff0000` limit.

| Windows | Guest time | Samples | Reported running | Reported waiting |
| --- | ---: | ---: | ---: | ---: |
| 5–19 | 450 s | 70,793 | 36% | 64% |

| Wait or function | Share | Work sampled |
| --- | ---: | --- |
| `sem_wait` | 63.4% | Generic semaphore wait |
| `_irq_scoped_cleanup` (KOS `genwait_wait` resume PC) | 30.6% | Resume from a KOS wait |
| `CWorld::UntargetEntity` | 1.2% | Entity reference cleanup |
| `FilterBitmap` | 0.4% | Texture filtering |
| `irq_restore` | 0.3% | Interrupt state restore, commonly from the mutex unlock path |
| `strcasecmp` | 0.3% | String comparisons |
| `CWorld::EntityFromID` | 0.3% | Entity lookup |
| `DitherBitmap` | 0.3% | Texture dithering |
| `IncrementByteWithClip` | 0.2% | Texture dithering helper |
| `twid_compute_index` | 0.1% | Texture upload via `glTexImage2D` |
| `DCReadShrunkFrame_t` | 0.1% | Texture frame reading and shrink |
| `inflate_fast` | 0.1% | GRO decompression |

Disassembly puts the recurring `8c1e943a` PC immediately after the call to `thd_block_now` inside `genwait_wait`. That resume PC can be counted as running when the game thread becomes runnable, so the reported running percentage overstates active work. The `sem_wait` tag identifies the synchronization primitive only. Trace the request or wait owner before attributing most of the load time to disc reads.

Texture filtering, dithering and twiddling support a focused offline texture-conversion trial. Measure the time from load request to first frame, texture upload time and VRAM on one large opaque world texture with matching views. The current sample ranking gives decompression low priority.

## Karnak fight

The route used the minigun into the first corridor, moved through `(735, 2048)` to `(677, 2048)` in X/Z, switched to rockets and grenades, and fought nearby Headmen and Gizmos. The two selected windows span roughly VBlanks 36,000–39,600. The final controller burst and aim sequence ended at 39,113 and nearby enemies remained active afterward. The run stayed in Karnak through both windows without an allocation failure. The lowest heap-ceiling headroom was 660 KiB.

| Window | Guest time | Samples | Reported running | Reported waiting |
| --- | ---: | ---: | ---: | ---: |
| 21 | 30 s | 4,173 | 58% | 42% |
| 22 | 30 s | 3,315 | 92% | 8% |
| Both | 60 s | 7,488 | 73% | 27% |

| Wait or function | Share | Work sampled |
| --- | ---: | --- |
| `sem_wait` | 21.0% | Generic semaphore wait |
| `_irq_scoped_cleanup` (KOS wait resume PC) | 15.4% | Resume from a KOS wait |
| PVR wait render done | 6.2% | PowerVR completion wait |
| `_ieee754_sqrt` | 5.2% | Math via `sqrt` |
| `irq_restore` | 4.1% | Interrupt state restore |
| `generateElementsFastPath` | 1.5% | GLdc indexed vertex generation |
| `AABBox::HasContactWith` | 1.1% | Brush collision via `CClipMove::ClipMoveToBrushes` |
| `CClipMove::ClipToNonZoningSector` | 1.0% | Brush collision |
| `memcpy_fast` | 1.0% | Most common sampled caller was `generateElementsFastPath` |
| `glPackHalfFloat` | 0.9% | Most common sampled caller was `generateElementsFastPath` |
| `glPackNormal` | 0.8% | GLdc vertex generation |
| `packColour` | 0.7% | GLdc compact list packing |
| `packSubmission` | 0.3% | GLdc compact list packing |
| `SceneListSubmitBlocks` | 0.1% | Submission to the PowerVR |

The report listed PCs equivalent to 53% of the recorded running samples across the fight. Window averages from the separate frame timers ranged from 70.7 to 206.4 ms per frame and from 12.9 to 30.3 ms per frame inside GLdc draw calls. One busy report averaged 190 draw calls, 11,711 vertices and 30.3 ms in GLdc draw calls per frame. Frame workload varied with view direction, enemy activity and newly loaded effects.

## First strip target

Start at brush batches from `DrawPort_RenderScene.cpp` as they enter GLdc's `generateElementsFastPath`. Feed four indices into the fast path for two adjacent, consistently wound triangles in an opaque brush polygon. Reducing indices before generation targets the sampled copy and packing work in addition to reducing list records. Keep the existing clipping path for near-plane and scissored geometry and retain batch and material order.

GLdc already sends the scene lists through the SH-4 store queues in `SceneListSubmitBlocks`. That function and `sq_fast_cpy` each accounted for 0.1% of samples in this fight. The first test can reuse this direct submission path and measure the effect of feeding it fewer vertices. The indexed generator is shared with other geometry, so attribute savings to brush batches with a brush-specific counter in the comparison.

An offline count of consecutive reversed-edge pairs in Karnak's world brush triangle arrays found 8,349 candidate pairs across 64,698 indices. Converting all of those pairs would remove 16,698 index references, about 25.8% in the scanned world geometry. Visibility, render pass and clipping constraints will determine the reduction on the replay. Compare matched frames for winding and near-plane rendering and report brush input indices, compact list records, GLdc draw time and minimum heap headroom.

To reproduce the function tables, pass the matching ELF and the log windows above to `profile_report.py`. Use `--each` with the full serial log to check the individual windows and `--addr2line` to select the DreamSDK `sh-elf-addr2line` tool.
