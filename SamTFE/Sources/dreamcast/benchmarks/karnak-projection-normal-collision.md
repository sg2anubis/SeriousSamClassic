# Karnak normal-collision memory replay

Two Flycast runs on stock 16 MiB used b658 plus Stop Game trim, Normal, Reios, normal disc timing, and the same GDI file set and per-level settings. Karnak used `flatshadows weaponcachepressure`, model mip cap 80 and precache 0. The replay used normal collision throughout, with god mode and ammo restocks as test fixtures. Navigation and combat input were adaptive, so the heap peaks are observations from comparable route segments. Sizes and scratch deltas at equal slot counts are directly comparable.

Both builds used the same Release configuration, 64 KiB game stack, `DC_PROFILE=ON` and `DC_ALLOC_TRACE=OFF`. The control ELF SHA-256 was `8e6e9d6d148e0efcc69461e397d1d04e7ac7244bc797f90542aff51fb3181468`. The compact ELF was `1d2c08a565885d616f20ad1dcb393817359c344512d12320b5f33c60dbd40f31`, with the expected `build option compactprojection` startup banner. The test source contains a small cumulative counter at the renderer's empty-zoning `AddAllEntities` branch. Both counters started at zero and remained zero through the recorded routes, including both side-switch cutscenes.

| Checkpoint or metric | Original holder | Compact holder |
| --- | ---: | ---: |
| Linked SH-4 holder size | 1,628 B | 436 B |
| Four-slot allocation | 6,512 B | 1,744 B |
| Closest sample to earlier failure, X/Y/Z | 666.54 / 2.00 / 2036.92 | 667.10 / 2.00 / 2038.80 |
| Slots at that sample | 20 | 20 |
| Renderer scratch there | 165,616 B | 141,776 B |
| Heap growth room there | 480 KiB | 488 KiB |
| Largest free block there | 33,488 B | 93,288 B |
| Peak slots, both at second side switch | 88 | 88 |
| Renderer scratch peak | 498,624 B | 393,728 B |
| Growth room near scratch peak | 104 KiB | 288 KiB |
| Largest free block near scratch peak | 53,208 B | 38,920 B |
| Minimum growth room observed | 16 KiB | 16 KiB |
| Largest free block immediately before the fatal growth request | 16,320 B | 8,200 B |

The holder saves 1,192 B per slot (73.2%), 4,768 B per four-slot block, and 104,896 B (102.44 KiB) at 88 slots. The full renderer scratch delta matched that size reduction. Largest free block measured committed chunks and the allocator top chunk. Growth room measured distance to `0x8cff0000` separately.

The earlier ghost-assisted run passed near (665.37, −0.33, 2037.48), reached 196 projection slots and failed a 6,512 B array allocation. On the ground, both builds passed near that X/Z with only 20 slots and no empty-zoning fallback. The later regular increase to 88 slots remained below the ghost-run peak. This establishes that the ground route did not reproduce the original burst. The original trace did not contain the cumulative fallback counter, so the exact cause of its burst remains open.

The original build stopped outside the temple at about (622.58, 4.00, 1789.50). It reported a cold `GrenadeLauncher.mdl` and attempted to grow the heap from `0x8cfec000` to `0x8cff1000`, 4 KiB over the ceiling. The compact build continued in the same area with the grenade launcher selected, and fired it. The subsequent controller sweep started switching from grenade to rocket and passed through the minigun load. The last asset in the log was `Models/Weapons/MiniGun/Body.mdl`. The requested heap break was `0x8cff2000`, 8 KiB over the ceiling. The game stopped before the harness could confirm rocket or minigun selection, and neither run reached the third switch. The final asset log names give the active load paths. The failing allocator request sizes require an allocation-site trace to assign exactly.

Keep the compact layout opt-in. It reduces retained renderer memory and got past the grenade load but left a reproducible weapon-working-set limit near the temple. The trial was emulator-only.

## CLight census

All observed first-render light blocks in the original trace came from `CLight_New`: 1,155 instances × 368 B = 425,040 B. Linked field offsets put the base entity at bytes 0–151, the light properties and animation objects at 152–303, the embedded light source at 304–363 and the initialized flag at 364–367. A live walk of both runs found the same 1,155 lights.

| String property | Nonempty | Unique heap payload including terminators | Allocator chunk bytes in the control |
| --- | ---: | ---: | ---: |
| Description | 1,155 | 15,582 B | 23,024 B |
| Name | 925 | 12,505 B | 20,232 B |
| Light animation filename | 21 | 630 B | 840 B |
| Ambient light animation filename | 0 | 0 B | 0 B |

These string buffers sit outside the 368-byte objects. Empty fields use a shared static string. The compact run measured the same string payload and 8 B less allocator padding in names.
