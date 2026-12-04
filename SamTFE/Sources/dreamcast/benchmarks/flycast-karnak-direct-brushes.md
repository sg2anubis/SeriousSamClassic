# Direct opaque brush submission in Karnak

A/B on stock 16 MiB Flycast, New Game on Normal. Both runs used the latest profiler already on the memory branch, `profile`, `brushstrips`, Karnak's `flatshadows weaponcachepressure` settings and the same 44-action fight tape as the [paired-index trial](flycast-karnak-brush-pairs-86d353e.md). Both used the [prepared Karnak texture archive](flycast-karnak-native-textures.md), so the A/B covers both VQ and PAL8 texture state. The two discs used the same ELF. The candidate added `directbrushes`.

| Artifact | SHA-256 |
| --- | --- |
| Matching ELF | `c2a0cf32cb5312db572737e30ce0b7878d521c8a745b08c7bfa56b40aeb29ba6` |
| Control CDI | `8ec4e5a78274d0a4e81c359b949fae0789a5f01f3b8911d06c184171224285e7` |
| Direct CDI | `1b0e5703035dbdc5cb41f850ba95b510f0e1ca52351ff861e27937d7a7941677` |

## Submission and memory

The trial reuses the brush pair index order, GLdc's compiled material header and the existing opaque-list scene ownership. It transforms the positions with the combined SH-4 matrix and writes packed PowerVR records into a bounded stack buffer. Fully visible blocks go straight through the KOS store queues. When a pair crosses the near plane, the two original triangles go through the existing GLdc near clipper. Each direct batch drains preceding opaque GLdc records before submission, and a subsequent direct batch can reuse its header while the material state is current. Models, particles, translucent and keyed surfaces, fog and haze groups, and scissored or specialized texture state use the ordinary GLdc route.

The vertex buffer uses 1,088 bytes on the game stack. The compiled direct routine's own stack frame is 1,476 bytes including that buffer and saved registers. The existing near-clip helper has its own frame. The implementation adds no dynamic buffer allocation and uses the existing 48 KiB game stack. Compared with the previous texture-trial build, the ELF added 2,476 bytes of text and 32 bytes of BSS.

A host check of the brush record generator exercised the block size, header reuse, ARGB packing, and the source winding and triangle order through both visible and near-plane paths.

## Fight replay

Frame rate uses the equally long 49-second samples aligned to each run's fight-tape start. GLdc draw time is weighted across the four complete timing reports within each sample. The game component is the engine's separate gameplay timer.

| Measure | Paired strips | Direct brush path |
| --- | ---: | ---: |
| FPS | 5.57 | 8.80 |
| GLdc draw time per frame | 21.38 ms | 18.53 ms |
| Engine game time per frame in the same timing reports | 105.7 ms | 46.9 ms |
| Minimum heap-ceiling headroom | 644 KiB | 732 KiB |

Both runs finished the tape and logged all 20 VQ and two PAL8 uploads without a load or allocation failure. The candidate's direct route handled 4,389 opaque brush draws and 104,270 records, about 62% of brush records in those timing reports. It passed 2,121 blocks through the near clipper. A block can contain both visible and clipped triangles.

The two runs replayed the same input, but simulation time and the resulting views and combat workload diverged. Most of the raw FPS gap coincided with the change in the game timer. The draw-time change is the renderer-facing measurement in this fight, and the fixed-view test below holds the scene constant.

The sampler captured a common 30-second fight window at VBlanks 34,236–36,032, with 3,653 samples for the control and 3,714 for direct. Indexed generation, copying and packing remained visible in both profiles. The ordinary GLdc route still draws much of the frame, and the candidate rendered more frames during the window.

## Fixed view and image comparison

For a within-process control, the candidate game was paused in the near-wall view, and the switch was turned off and back on with the same pose and scene. With identical scene input, GLdc draw time went from **11.7 to 11.4 ms per frame**, and frame rate was **25.13 to 25.19 FPS**. Each figure uses complete timing reports within a 45-second interval.

Both matching 640×480 image pairs were pixel-identical. The first capture looked down at the wall and floor seam, and the second looked across the courtyard and columns. Both direct captures submitted strips and recorded near-plane pairs on the clipper path.

| View | Differing RGB pixels | Matching PNG SHA-256 |
| --- | ---: | --- |
| Near wall and floor | 0 | `2e24fece0c1f2bd793a8140f380bc0acdb4ed543b5a0809a84422c2f370193a2` |
| Courtyard and columns | 0 | `9faeef50ff20cd87815f9610a6e48ce399a14b9050da95f47915128fa8ee0b3e` |

`directbrushes` remains opt-in. The performance and image comparisons were made in Flycast.
