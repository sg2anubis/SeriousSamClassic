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

A separate pools-off replay with the two options enabled uses a losslessly stored combat group to test the remaining ZIP pressure. No retail CDI has been built. Keep the original b666 image on hold.
