# Stock 16 MiB follow-up: Pyramid, Metropolis and Karnak

## Replay setup

Both collision tests restore the original saved fights with the SH-4 ELF from the previous sector-rejection test (`d296513`, SHA-256 `11cdb21f883487fb87ae02fb6849b63656db9acf7b23a0e1ae2fffcc386c57e5`). Flycast ran with 16 MiB, fast reads, single-threaded rendering, `clipsectorbox`, `profilephases` and `profile`. A host Lua observer read the existing linked physics timers at boundaries. The guest executable and disc data were identical. Phase timers add overhead and nest, so their rows cannot be added to estimate frame time. The original game actions, spawn state and camera came from the saves. No cheats were added by this observer.

## 1. Pyramid opening

The saved native opening wave began with nine active Kleers. The replay processed exactly **360 ticks** (2813 → 3173) in **30.07 emulated seconds**, rendering 93 frames at **3.09 FPS** and **59.87% of normal simulation speed** over the whole replay. The two complete phase reports after the initial partial report cover 42 frames. The fight became heavier over those windows, which is why their average frame time is higher than the whole-replay FPS suggests.

| Phase | Instrumented ms per rendered frame |
| --- | ---: |
| Game | 415.02 |
| Draw | 65.43 |
| Movers | 378.41 |
| TryMove | 247.80 |
| Clip move | 227.70 |
| Brush collision | 181.65 |
| Entity events | 149.87 |
| Ray casts | 80.21 |
| Model collision | 43.21 |
| Timers | 32.93 |
| Targeting | 5.16 |
| CacheNearPolygons | 0.20 |

In those 42 frames there were 15,539 clips (370/frame), 18,280 dispatched events and 8,156 touches. AI made 5,397 path lookups and examined 3,844,052 marker candidates, with zero path searches or expanded path nodes. Targeting is timed separately. There is no exclusive timer for all AI, and the older inclusive stack output cannot supply one. Some event and ray work occurs inside movement or AI.

On the **whole 93-frame interval**, the independent legacy counters recorded 106.95 ms/frame for brush collision, 11.73 ms for the shared non-zoning enqueue loop, 1.34 ms combined for initial list setup and cleanup, and 0.38 ms for the polygon cache. Since the enqueue timer is shared with the cache, the counters place list setup, enqueue and cleanup at roughly **12.69–13.06 ms/frame** with brush enumeration excluded. They also measure 12.57 ms for non-zoning sector clipping, 1.88 ms for zoning sector clipping, 2.80 ms inside brush-polygon clipping, and 5.90 ms in `GetPositionsOfEntity` across collision paths. These whole-replay legacy numbers use a different denominator and timer setup from the later phase reports. The 42-frame phase windows recorded 28.81 ms non-zoning, 4.52 ms zoning and 48.67 ms projection preparation across collision paths.

## 2. Metropolis bend

A second replay from the same bend save stopped after 50 emulated seconds to keep the active fight from being averaged with the subsequent quiet stretch. It processed 1,002 ticks and rendered 267 frames (5.34 FPS). The five neighboring phase reports cover 268 frames, including one at the first report boundary. Their game/draw/swap times were **96.70 / 79.77 / 11.83 ms**; brush collision was **53.14 ms**. This window is busier than the earlier 45.08 ms average, which included some of the later quiet stretch.

| Subsystem | ms/frame | How measured |
| --- | ---: | --- |
| Non-zoning list enqueue and linked checks | 11.67 | Legacy loop timer, shared with near-cache traversal |
| Initial list + cleanup | 0.88 | Legacy timers, brush pass |
| CacheNearPolygons | 3.80 | Phase timer; legacy 3.80 |
| Non-zoning sector clipping | 1.70 | Phase timer |
| Zoning sector scan and clipping | 1.20 | Phase timer |
| Brush polygon including sphere/edge/point tests | 1.46 | Legacy timer; includes the narrowed polygon work |
| GetPositionsOfEntity | 0.66 | Legacy timer, all collision paths |
| Projection preparation | 2.55 | Phase timer, all collision paths |

The legacy counters use 267-frame boundary deltas here. Charging the whole cache cost against the shared enqueue timer gives a conservative lower bound. Initial setup, enqueue and cleanup account for **8.75–12.55 ms/frame** of the brush pass, before timing the outer search for candidate brush entities. This is enough to justify testing an early brush-mip rejection in isolation. The repeat recorded **96.1% of sector visits skipped** (2,025,807 of 2,107,221) and **126 clip moves/frame** (33,704 across the five reports). The 90-second repeat reached the same final sequence and player position as the previous post-clip run.

Two requested splits remain open. The existing `findnonzoning` legacy timer registered more time than its parent. Source review found that `CacheNearPolygons` stops that timer even though it has no corresponding start in that path. Its values are invalid for both maps. Precise brush-search time, separate point/cylinder timings, and clip counts by entity class require added counters. This exact-ELF run measured totals and the combined narrow polygon phase. It did not estimate a class distribution from the number of live enemies. Any subsequent instrumentation should close a timer exactly once at each active scope and attribute each clip to `cm_penMoving` at the entry point. Confirm trigger, collision and health parity with the original route.

## 3. Karnak temple weapon residency

The 16 MiB allocation trace and raw snapshot were taken at frame 5742, VBlank 46,380, with the rocket launcher equipped. The same run stopped at frame 5758 during minigun selection. The free-chunk ceiling remained 30,728 B before selection. The failed request was **52,920 B** for `MiniGun.mdl`'s frame array. Method and full failure record are in [the earlier minigun report](karnak-temple-minigun-fragmentation.md).

The staged column counts the base first-person AV17 chunk, validated against the matching archive. The resident columns use the live model stock and traced allocation payloads across all listed models in that family, including attachments, items, projectiles or shells if present. Other model bytes cover model objects, geometry and rendering arrays, animation metadata, collision/attachment metadata and strings followed from those objects. They exclude separate texture stock, decompression scratch, allocator overhead and unrelated effect models. The unselected guns' zero resident base bytes do not estimate what their other arrays would cost when loaded.

| Weapon | Staged base frames / B | Resident model objects | Resident frame B | Other resident model B |
| --- | ---: | ---: | ---: | ---: |
| Knife | 51 / 77,112 | 0 | 0 | 0 |
| Colt / double Colt (shared) | 92 / 139,104 | 4 | 139,980 | 130,578 |
| Single shotgun | 89 / 134,568 | 1 (spent shell) | 16 | 2,617 |
| Double shotgun | 129 / 198,144 | 0 | 0 | 0 |
| Tommy Gun | 23 / 1,656 | 0 | 0 | 0 |
| Minigun | 35 / 52,920 | 1 (spent shell) | 16 | 1,423 |
| Rocket launcher | 50 / 7,200 | 5 | 10,244 | 201,835 |
| Grenade launcher | 43 / 4,128 | 0 | 0 | 0 |
| Laser | 31 / 3,720 | 1 (projectile) | 1,584 | 28,797 |
| Cannon | 36 / 1,728 | 0 | 0 | 0 |

The Colt base model has two references. One is `CPlayerWeapons`' class component `0x1921e`. The other is the live player's `m_moWeaponSecond`, whose animation-data pointer is the very same `CModelData`. The primary weapon field points to the rocket launcher. Double Colt populates the off-hand model, and the rocket launcher setup leaves that field resident. The same off-hand object retains the Colt's three attachments, each with one reference beyond the two weapon/animator table references. The 139,104 B frame allocation matches the Colt frames byte for byte. This establishes the reference that keeps it in the heap after switching.

`weaponcachepressure` releases model and texture component entries under `Models/Weapons/` whose reference counts are fully accounted for by the weapon and animator tables, then frees unused model and texture stock. The normal game-loop sweep is eligible within 768 KiB of the stock break ceiling and at most once per two seconds. All 12 weapon models in the pre-switch snapshot had at least one reference outside those two tables. The recorded route logged ten positive sweeps, **2,224–393,176 B each**, or **1,999,312 B of net releases across the session**. That sum includes repeated loading/releasing and cannot be used as the amount saved at the switch. The log records bytes released per sweep, so exact per-asset historical frees were not attributed.

## 4. Karnak live small-block census

Same frame-5742 snapshot. Replayed allocation, reallocation and free events through VBlank 46,380. The ring reported zero lost events through the cutoff. There were 69,166 live traced allocations requesting 12,320,750 B. Requested payload is the size recorded by the trace. Physical bytes come from the allocator chunk header after excluding pointers inconsistent with the captured free lists or heap range. The 24 small-block records without a validated header count in the trace columns but contribute zero to physical totals.

| Requested size | Disjoint count | Disjoint payload B | Disjoint physical B | Cumulative count | Cumulative payload B | Cumulative physical B | Unmatched in band |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| ≤16 B | 19,060 | 231,173 | 398,064 | 19,060 | 231,173 | 398,064 | 3 |
| 17–32 B | 17,916 | 460,488 | 587,760 | 36,976 | 691,661 | 985,824 | 0 |
| 33–64 B | 14,433 | 695,804 | 787,416 | 51,409 | 1,387,465 | 1,773,240 | 19 |
| 65–128 B | 6,621 | 678,073 | 714,936 | 58,030 | 2,065,538 | 2,488,176 | 0 |
| 129–256 B | 2,877 | 502,958 | 519,984 | 60,907 | 2,568,496 | 3,008,160 | 2 |

Top ten owner callsites by count for requests **strictly less than 64 B**. Tags take precedence where the trace recorded one. Untagged rows use allocation return addresses, so callsite owners describe the allocation path.

| Owner from SH-4 symbols | Count | Payload B | Physical B |
| --- | ---: | ---: | ---: |
| Entity property read (`8c0b4cd4`) | 7,212 | 125,173 | 180,000 |
| Brush polygon-edge array path (`8c0d370e`) | 7,025 | 129,992 | 185,336 |
| Filename assignment (`8c038a66`) | 5,353 | 196,629 | 240,240 |
| Brush polygon texture read (`8c0d35ca`) | 3,411 | 109,152 | 137,296 |
| Brush sector read, allocation site 1 (`8c0d3614`) | 2,697 | 161,820 | 172,776 |
| Stream integer read path (`8c1a8c3e`) | 2,204 | 44,080 | 53,008 |
| Link entities to sectors (`8c09c50c`) | 1,652 | 84,464 | 91,600 |
| Brush sector read, allocation site 2 (`8c0d3742`) | 1,300 | 39,460 | 48,216 |
| Entity component construction (`8c0d0b42`) | 1,128 | 41,397 | 50,312 |
| Model mapping surface read (`8c04c3ae`) | 1,038 | 9,597 | 18,200 |

At ≤64 B, chunk headers and rounding account for approximately **386 KB** on top of 1.39 MB of payload. This sets a scale for a pool experiment. It does not predict savings or a new largest free block. Those depend on page capacity, alignment, metadata, lifetime mix, and fragmentation after the filename work. Brush arrays and entity property paths were two of the largest remaining groups by count. This round produced measurements only.
