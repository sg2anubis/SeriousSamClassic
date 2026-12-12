# Karnak allocator and filename-pool trials on stock 16 MiB

All four configurations got past the 52,920 B minigun frame array. All four later ran out of memory inside the weapon load. The small-block pool increased the largest free chunk at that checkpoint, but substantial free bytes stayed split across the general heap and pool chunks.

The test build used Claude's [dreamcast-small-block-pool at a4265fc](https://github.com/sg2anubis/SeriousSamClassic/tree/dreamcast-small-block-pool). Both pools compiled for SH-4, including the `DC_ALLOC_TRACE` wrappers. The trace ELF adds a local diagnostic hook that pauses the game thread immediately before the selected 52,920 B allocation until Flycast reads the heap. A three-second timeout releases the hook if the observer fails. The four RAM-test options used the same ELF (SHA-256 `68bcd0f2c30597f93740265f38d192d8ed64f56d21ec7ac39466fd15a89aeda2`). Only the two pool switches varied. The run used the original Karnak trace recipe, Normal, Reios, compact projection, flat shadows and Karnak weapon-cache pressure. God mode and ammo grants supplied a repeatable start. Movement and firing on the temple approach came from controller scripts. Contact and retry counts varied, so the four heaps are measured at the same allocation and comparable location with different combat histories.

## Cold load and minigun

The same boot-to-first-gameplay metric gave 179.217 s off, 179.283 s with small blocks, 179.300 s with shared filenames and 186.800 s with both. The separate both-on reload process also took 186.800 s on its cold load. This is guest VBlank elapsed time at nominal 60 Hz, from level selection to the first gameplay frame. Both together added 7.58 s (4.2%) in this trace build.

| Switches | Heap break | Growth below ceiling | Free inside committed heap | Largest existing free chunk | Outcome |
| --- | ---: | ---: | ---: | ---: | --- |
| Both off | `0x8cfdf000` | 69,632 B | 58,592 B | 38,240 B | Got past the 52,920 B frames by growing the heap. Later 7,680 B allocation failed during the switch. |
| Small blocks only | `0x8cfea000` | 24,576 B | 262,352 B | 71,952 B | Got past the 52,920 B frames. Later 5,040 B allocation failed during the switch. |
| Shared filenames only | `0x8cfd4000` | 114,688 B | 96,280 B | 56,328 B | Got past the 52,920 B frames and reached the Barrels assets. Later 11,952 B allocation failed. |
| Both on (retry) | `0x8cfd7000` | 102,400 B | 275,672 B | 58,688 B | Got past the frames and reached the Barrels assets. Later 5,520 B allocation failed. |

All four measurements reached (621–622, 4.0, 1791–1792). The weapon's current slot was changed to 7 before the later failures, but the game frame counter had stopped and bullets had remained unchanged. Treat these arms as failed switches. Reported failure sizes are the engine's `operator new` requests. The corresponding heap-growth increments were rounded separately. The stock ceiling on these tests was `0x8cff0000`.

The free-chunk histogram includes the top chunk. Bucket order is below 64 B, 64–255 B, 256–1,023 B, 1,024–4,095 B, 4,096–16,383 B, 16,384–65,536 B and above 65,536 B.

| Switches | Histogram | Pool chunks / pages / live blocks | Free class slots / unassigned pages | Filename names / refs / block bytes / table bytes | Pool fallback calls |
| --- | --- | --- | --- | --- | ---: |
| Both off | 212 / 17 / 9 / 3 / 0 / 1 / 0 | 0 / 0 / 0 | 0 / 0 B | 0 / 0 / 0 / 0 | 0 |
| Small blocks only | 742 / 160 / 15 / 9 / 30 / 0 / 1 | 24 / 372 / 50,163 | 37,400 / 49,152 B | 0 / 0 / 0 / 0 | 0 |
| Shared filenames only | 205 / 47 / 20 / 9 / 0 / 1 / 0 | 0 / 0 / 0 | 0 / 0 B | 99 / 2,400 / 4,635 / 4,096 | 0 |
| Both on (retry) | 677 / 171 / 24 / 8 / 32 / 2 / 0 | 23 / 353 / 47,896 | 42,552 / 61,440 B | 99 / 2,410 / 4,635 / 4,096 | 0 |

The first both-on attempt cleared both temple switches and reached (622.54, 4.0, 1800.51). Controller retries and another rocket-launcher load changed the working set before the minigun trigger. The replay then stopped on a heap-growth failure after logging `Models/Weapons/RocketLauncher/RocketLauncher.mdl`. No 52,920 B request occurred on that attempt. Immediately afterwards the break was `0x8cfed000`, free inside the heap was 247,336 B and the largest chunk was 10,312 B. The pool had 22 chunks, 58,576 B of class-slot spare room and no unassigned pages or allocator fallbacks. The second attempt limited weapon cycling after setup and measured the actual minigun request at (621.15, 4.01, 1791.12). The game stopped at frame 2526 after a 5,520 B request. The subsequent firing input did not advance the frame counter or consume ammunition. The two attempts are separate observations.

## Stop Game and pool retention

With both options enabled, cold Karnak → Stop Game → Karnak → Stop Game → Hatshepsut reached gameplay at every load in one process. The final Hatshepsut leg used native New Game Normal because the Custom Level list did not provide the opening map. The player moved 15.35 m after NETRICSA closed and stayed alive. At the stable menu samples, most freed bytes stayed in pool chunks with live slots.

| Stage | Chunks held | Chunks freed, cumulative | Unassigned pages, bytes | Free class slots, bytes | Filenames / references |
| --- | ---: | ---: | ---: | ---: | ---: |
| Cold Karnak, seven seconds into gameplay | 22 | 0 | 65,536 | 51,184 | 99 / 2,442 |
| Menu after first Stop Game | 20 | 2 | 741,376 | 325,488 | 6 / 7 |
| Reloaded Karnak before second Stop Game | 22 | 2 | 0 | 106,960 | 99 / 2,442 |
| Menu after second Stop Game | 21 | 3 | 761,856 | 367,024 | 6 / 7 |
| Hatshepsut after reaching gameplay | 21 | 3 | 544,768 | 31,024 | 92 / 498 |

After the first Stop Game, the general heap had 9,483,320 B free with a 716,808 B chunk. After the second, it had 9,470,304 B free with a 552,976 B chunk. File names largely released on both stops. The pool kept 1.25–1.31 MiB of chunks in the menu, including about 1.02–1.08 MiB of unassigned pages and unused class slots. Those bytes were available for later small allocations and remained outside the general heap.

## Metropolis parity and FPS

This build kept allocation tracing and legacy profiling disabled. It recreated the shared bend checkpoint at (552.13, 0.002, -33.66). The scene included a Headman, Walker and roof enemies at capture. Both brush collision switches were held on. The pools were enabled from boot and already-populated assets remained in the saved state. The harness then changed both switches after restoring the checkpoint. This isolates handling of new allocations, loads, and frees under either switch state during the same combat sequence. It does not compare the residency of independently loaded Metropolis worlds.

| Replay | Both off | Both on | Both off repeat |
| --- | ---: | ---: | ---: |
| Tick-locked CRC matches | 480/480 | 480/480 | 480/480 |
| FPS with the tick checks | 2.523 | 2.520 | 2.523 |
| Game speed with the tick checks | 62.03% | 61.85% | 62.03% |

For the probes-off sequence, both on/off/on measured **9.406 / 9.413 / 9.406 FPS** and **99.45% / 99.52% / 99.45%** game speed. All three rendered 227 frames. The off arm finished one VBlank earlier. The trial detected no material FPS or game-speed change in this scene. The timed sequence used neutral input and the exact same starting save. The three ending player states also matched.
