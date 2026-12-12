# Karnak stock 16 MiB memory budget

## Setup

Flycast, stock 16 MiB, Normal, Reios, fast disc reads off. Emulator-only GDI with the existing b658 + Stop Game data and settings, including Karnak's `flatshadows weaponcachepressure`, model mip cap 80 and precache 0. The Release trace ELF was built from local `017acd8`, the source-equivalent Stop Game patch published as [3800fce](https://github.com/sg2anubis/SeriousSamClassic/commit/3800fce), with `DC_ALLOC_TRACE` and a diagnostic-only fixed-size model census. The executable stamped `659+ / 017acd8+`, SHA-256 `0c289f24e3ef0af5dbecce2c7df1f40820cad6b4e3fa994da743831581d2efa0`. Code and memory settings were unchanged for gameplay. God mode, test ammo and one paired ghost toggle were used. Normal collision was restored before the failure. This was a different route and failure from the uninstrumented minigun run.

## RAM budget

Rows are sorted by measured or inferred bytes at the near-failure checkpoint. Live payload is reconstructed from successful allocations, reallocations and frees, using the linked caller and inline chain. The trace reported no dropped events, unpaired frees or duplicate live pointers at either checkpoint. Generic call sites with multiple possible owners stay unclassified. The reconciliation gap includes allocator overhead and any live bytes the wrappers do not isolate. ELF bytes and growth room are shown alongside heap consumption. The system's low 64 KiB, top 64 KiB and section padding explain the remaining address-space reservation. KiB uses 1,024 B.

| Category | First rendered, VBlank 12911 | Lowest pre-failure, VBlank 21662 |
| --- | ---: | ---: |
| ELF image including trace | 3,657,330 B | 3,657,330 B |
| World geometry, BSP and brushes | 3,455,528 B | 3,455,528 B |
| Entities and session | 2,537,447 B | 2,543,185 B |
| Other or unclassified | 2,118,998 B | 2,251,661 B |
| Model data | 1,865,953 B | 1,893,498 B |
| Engine renderer scratch | 173,024 B | 841,052 B |
| Live heap reconciliation gap | 465,336 B | 476,006 B |
| Textures in main RAM | 272,124 B | 300,556 B |
| Shadow maps | 240,645 B | 260,769 B |
| Runtime and thread stacks | 206,473 B | 206,473 B |
| Free inside committed heap | 431,832 B | 198,536 B |
| GLdc polygon lists | 172,576 B | 197,248 B |
| GLdc tables and scratch | 167,716 B | 168,040 B |
| File/stream buffers | 140,440 B | 140,440 B |
| Stock bookkeeping | 38,996 B | 40,020 B |
| Sound in main RAM | 9,296 B | 11,500 B |
| Uncommitted heap growth room | 692,224 B | 4,096 B |

The normal Release ELF uses 3,520,130 B across loaded sections. The trace ELF uses 3,657,330 B, including a 131,072 B ring. Release versus diagnostic `.text` is 2,246,376 versus 2,250,248 B, `.data` is 80,152 B each, and `.bss` is 422,492 versus 553,596 B. The remaining loaded sections include read-only data and exception tables. The game stack reserves 65,536 B, and its observed watermark reached 24,872 B. The allocated stack is included in the runtime/threads attribution and is already accounted for in the heap budget.

The first checkpoint has 11,399,216 B of traced live payload. The measured heap had 11,864,552 B in use and 431,832 B free, with a 5,128 B largest block and 692,224 B growth room. The second checkpoint has 12,309,970 B of traced live payload. Based on the unchanged arena origin `0x8c38cf40`, the latter heap had 12,785,976 B in use and 198,536 B free, with a 6,152 B largest block and only 4,096 B of growth room. Before the burst at VBlank 21660 it had 256,584 B free, a 21,512 B largest block, and 307,200 B growth room. AICA sound RAM and PVR texture memory are separate and excluded.

### Immediate cause

VBlank 21664 rejected 8,192 B of heap growth from `0x8cfef000` to `0x8cff1000`. Lost allocation was `new(6512)`, return PC `0x8c08133e`. Disassembly puts that return PC immediately after the `jsr` into `CRenderer::PrepareBrush` inside `CRenderer::AddNonZoningBrush`. That preparation grows `re_aprBrushProjections` in four-element blocks and retains capacity across frames. From VBlank 21660 to 21662 the same call site went from 71,764 B to 319,676 B. The exact-size allocation grew from 11 to 49 live blocks, or 247,456 additional bytes in two VBlanks. The broader renderer scratch category increased by 355,428 B in those two VBlanks, and 668,028 B over the opening. Resident world geometry stayed level at 3,455,528 B, and model allocation attribution grew only 27,545 B from the opening. The 5,056 B minigun model failure on the earlier uninstrumented route remains distinct. Verify the projection growth on a matched normal-collision route before changing capacity or lifetime.

Largest specifically identified resident allocations include 1,390,168 B of `CBrushPolygon` arrays and 522,060 B of `CBrushVertex` arrays. The largest ambiguous site was a generic `CStaticArray<long>::New`, 801,768 B at first render and 869,052 B before failure. High-volume entity instances included 425,040 B of `CLight` and 408,128 B of `CModelHolder2` at first render.

## Model stock census

Values below are engine `GetUsedMemory` estimates and have a different accounting boundary from allocator attribution. Frame 552 contains 135 stock entries totalling 1,981,706 B. Frame 2328 is the last census before the burst and contains 144 entries totalling 2,101,802 B. The final two-VBlank increase is renderer allocation traffic. Names are relative to `Models/`.

| Rank | Opening model | Bytes | Last pre-burst model | Bytes |
| ---: | --- | ---: | --- | ---: |
| 1 | Weapons/MiniGun/Body.mdl | 130,052 | Weapons/Colt/Colt.mdl | 177,791 |
| 2 | Player/SeriousSam/Player.mdl | 114,603 | Player/SeriousSam/Player.mdl | 114,603 |
| 3 | Player/SeriousSam/Body.mdl | 108,062 | Player/SeriousSam/Body.mdl | 108,062 |
| 4 | Weapons/Knife/Knife.mdl | 105,878 | Weapons/RocketLauncher/Body.mdl | 95,706 |
| 5 | Weapons/MiniGun/MiniGun.mdl | 89,834 | Ages/Egypt/Gods/Amon/AmonGold.mdl | 51,565 |
| 6 | Weapons/MiniGun/Barrels.mdl | 52,604 | Enemies/Beast/Beast.mdl | 51,509 |
| 7 | Ages/Egypt/Gods/Amon/AmonGold.mdl | 51,565 | Enemies/ElementalLava/ElementalLava.mdl | 49,463 |
| 8 | Enemies/Beast/Beast.mdl | 51,509 | Ages/Egypt/Traps/Spikes01/Spikes.mdl | 44,824 |
| 9 | Enemies/ElementalLava/ElementalLava.mdl | 49,463 | Weapons/Colt/ColtMain.mdl | 44,748 |
| 10 | Enemies/Scorpman/Scorpman.mdl | 42,578 | Enemies/Scorpman/Scorpman.mdl | 44,534 |
| 11 | Enemies/Headman/Headman.mdl | 39,799 | Enemies/Headman/Headman.mdl | 41,441 |
| 12 | Enemies/Woman/Woman.mdl | 37,491 | Enemies/Woman/Woman.mdl | 37,491 |
| 13 | Enemies/Headman/Projectile/Blade.mdl | 32,655 | Weapons/RocketLauncher/RotatingPart.mdl | 35,923 |
| 14 | Ages/Egypt/Traps/Spikes01/Spikes.mdl | 31,256 | Enemies/Headman/Projectile/Blade.mdl | 35,229 |
| 15 | Enemies/Boneman/Boneman.mdl | 29,102 | Ages/Egypt/Objects/Horns03/Horns.mdl | 34,055 |

## GLdc capacities

The traced Karnak first frame held 16 / 8 / 144 KiB of opaque, punch-through and translucent list capacity. At the pre-failure peak it held 32 / 48 / 112 KiB, 192 KiB combined. Raw allocation sizes for the traced lists were 172,576 B and 197,248 B respectively. Independent per-list maxima on this traced route were 32 / 48 / 168 KiB. The simultaneous total peaked at 192 KiB.

Earlier play traces give the following independent maxima and most simultaneous bytes. List changes are observed net 8 KiB capacity movements. They include transfers between lists under `shareglblocks` and cannot distinguish malloc/free from reuse or count moves that cancel between samples.

| Run | O peak | P peak | T peak | Simultaneous max | Observed block increases O/P/T | Observed block decreases O/P/T |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| b658 + Stop Game, cold opening | 32 KiB | 8 KiB | 168 KiB | 192 KiB | 5 / 0 / 17 | 5 / 0 / 18 |
| b658 + Stop Game, reload opening | 32 KiB | 16 KiB | 160 KiB | 184 KiB | 4 / 1 / 16 | 2 / 0 / 3 |
| b658 + Stop Game, uninstrumented cold combat | 32 KiB | 48 KiB | 240 KiB | 280 KiB | 75 / 21 / 90 | 73 / 19 / 66 |
| Makeover, Metropolis gameplay | 32 KiB | 224 KiB | 568 KiB | 624 KiB | 277 / 204 / 297 | 277 / 204 / 297 |

The Makeover archive recipe and renderer switches differ from the fixed b658 GDI. The Metropolis result provides a workload datapoint for sizing and requires same-build replay before comparing it to Karnak or choosing a pool size.
