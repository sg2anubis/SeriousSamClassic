# Karnak bounded texture scratch and whole-frame model pages

## Changes under test

- `boundedtexscratch` uses a single input row and per-column sums when the old downsample strip would exceed 4 KiB and the alternative uses less memory. It keeps the original rounding and color packing. A host test of the actual old and new functions compared 250 RGB and RGBA inputs and matched every output byte. For a 512×256 RGB input reduced by 8, scratch fell from 12,288 B to 2,304 B, a 9.75 KiB saving. This matches the dimensions of the minigun barrels' input. The separate destination mip buffer is still required.
- `pagedmodelframes` reads large modern 16-bit AV17 arrays directly into whole-frame pages targeting at most 8 KiB per allocation whenever a frame fits in that space. Runtime lookup returns the contiguous requested frame, and writing the model still emits the original AV17 format. The existing AV16 path and the 8-bit path keep their previous layouts. A host round-trip verified all 256 original frames across three archive fixtures. Colt's 139,104 B array became pages up to 7,560 B, Double Shotgun's 198,144 B array became pages up to 7,680 B, and minigun's 52,920 B array became pages up to 7,560 B. These reduce the contiguous request size. The same underlying frame payload remains resident.
- Both options are off by default and do not change weapon asset data. The tests use the earlier lossless sparse-bump archive, the stock Karnak per-level settings, and a 16 MiB Flycast configuration. The controller harness supplies god mode and ammo and confirms firing through actual ammo changes.

## Flycast results so far

The traced builds with the options enabled advanced beyond the previously captured barrel-texture allocation. Both no-pool variants went on to fail in a minigun mip reader, on 5,056 B and 3,680 B requests. The 16 KiB trace failed opening a compressed sound at the 32,768 B DEFLATE window.

The three non-trace comparison arms share ELF SHA-256 `e34bb3293ef7e4e961400669a800fa999996eb5030bdd9bb433845782e133e43`. The non-trace executable's resident span is 135,328 B smaller, including the 128 KiB trace ring. The sparse archive and the Karnak rules are identical across these arms.

| 16 MiB non-trace arm | Result |
| --- | --- |
| Both options on, 16 KiB pool plus shared filenames | Minigun fired 30 rounds and Double Shotgun fired four shells. The controller later met a doorway obstruction while the guest kept rendering. Gameplay advanced from frame 3507 after the shotgun shots through frame 4508 with no allocation failure. Minimum sampled uncommitted heap was 4 KiB. |
| Both options on, both pools off | The minigun model, barrels and body textures loaded. The first shot was not verified. Heap growth failed at frame 3496, requesting break `0x8cff2000` from `0x8cfeb000`. The last sample showed 176,192 B free inside the heap with a 25,152 B largest chunk and 20 KiB of growth room. The last named asset was `MiniGunItem.mdl`; the failed caller and exact requested payload are unknown in this non-trace arm. |
| Both options off, both pools off | Minigun fired 24 rounds. The following weapon cycle stopped at frame 5794 while loading `Models/Weapons/TommyGun/TommyGun.mdl`. A 6,456 B request failed with 5,720 B in the largest free block and 4 KiB of available growth. The route never reached the Double Shotgun. |

No retail CDI has been built. Keep the original b666 image on hold.

## Stored combat archive with both pools off

Stored 189 additional effects, weapon models and weapon sound entries without ZIP compression. The archive payload grew by 5,350,229 B (5.10 MiB). All original uncompressed member sizes and CRCs matched. The staged archive matched the production CLI member by member in filename, payload size, CRC and ZIP compression method.

The cold run reached the temple, fired 29 minigun rounds and began cycling toward the Double Shotgun. The harness initially treated a rejected heap-growth request as fatal even though the guest recovered and advanced. Restoring the temple checkpoint in the exact same GDI and requiring a real guest fatal signal reproduced play past the warning. On that replay the minigun fired 24 rounds, the Double Shotgun equipped, and a later allocation failed before a shotgun shot was verified. The last memory sample after the stop had 83,144 B in the committed heap, a 14,280 B largest free block, and 8,192 B nominal distance to the stock ceiling. KallistiOS rejects growth whose resulting break equals the ceiling.

A further opt-in candidate shares byte-identical weapon frames. It is undergoing a fresh both-pools-off replay.
