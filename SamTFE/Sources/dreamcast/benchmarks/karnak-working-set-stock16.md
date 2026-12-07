# Karnak stock 16 MiB working set and private filenames

This is the both-pools-off Karnak temple run from the allocator trial. It used the stock 16 MiB ceiling, the same Normal campaign disc settings, compact projection, flat Karnak shadows, and the existing weapon-cache pressure policy. Its ELF had the allocator trace ring, which occupies 128 KiB of the static image. The clean retail b666 CDI has a separate smoke report. Do not compare the absolute room between the two builds without accounting for their build flags and trace storage.

## Live payload by owner

Values are allocation payload bytes at the indicated VBlank. The trace had zero missed records, unmatched frees, or duplicate live pointers. Owning groups use the recorded allocation caller and resolved inlines. Unclassified includes generic array allocators without enough evidence to assign their callers. The model graph below provides a second view of some of those allocations.

| Allocation owner | First gameplay, VBlank 12786 | Immediately before failure, VBlank 40119 | Change |
| --- | ---: | ---: | ---: |
| World geometry, BSP and brushes | 3,455,528 | 3,455,528 | 0 |
| World entity relation pages | 282,624 | 282,624 | 0 |
| World shadow maps / layers | 235,491 | 272,263 | +36,772 |
| Entities and session | 2,536,148 | 2,619,848 | +83,700 |
| Model call sites | 1,664,544 | 1,983,954 | +319,410 |
| Main-RAM textures | 260,724 | 369,400 | +108,676 |
| Main-RAM sound | 9,296 | 13,820 | +4,524 |
| GLdc polygon lists | 57,440 | 197,248 | +139,808 |
| Other GLdc tables and scratch | 151,272 | 168,124 | +16,852 |
| Engine renderer arrays and scratch | 0 classified | 576,856 | +576,856 |
| Strings and filename buffers | 459,389 | 462,835 | +3,446 |
| Runtime, including thread stacks | 206,545 | 206,545 | 0 |
| File / stream buffers | 148,952 | 148,952 | 0 |
| Stock bookkeeping | 38,996 | 40,020 | +1,024 |
| Other or unclassified | 1,246,895 | 1,668,674 | +421,779 |
| **Live requested payload** | **10,753,844** | **12,466,691** | **+1,712,847** |

Karnak grew by about 1.63 MiB of live payload between these two points. The largest identified growing group is renderer arrays and scratch (563 KiB), followed by model call sites (312 KiB), GLdc lists and scratch together (153 KiB), and main-RAM textures (106 KiB). Brush geometry is the largest resident group and is already present at the first frame. Zero classified renderer scratch at first gameplay means this caller grouping did not identify it at that sample.

### Reconciliation against stock system RAM

The loaded ELF and globals occupy the range from `0x8c010000` to `end = 0x8c3913bc`, or 3,675,068 B including section gaps. Its `.text` is 2,259,144 B, `.rodata` 313,144 B, `.data` 80,152 B, and `.bss` 553,404 B, plus the other resident sections and alignment. The segment span is used for the additive table. The region below the program and the high reserve beyond `0x8cff0000` account for 131,072 B together.

| System-RAM budget | First gameplay | At failure |
| --- | ---: | ---: |
| Low boot area and high reserve | 131,072 B | 131,072 B |
| ELF, kernel linked into it, globals and section gaps | 3,675,068 B | 3,675,068 B |
| Live traced payload | 10,753,844 B | 12,466,691 B |
| Free inside committed heap | 745,368 B | 13,992 B |
| Heap residual above ELF end (headers, alignment, early allocations, untracked stores) | 443,768 B | 486,297 B |
| Uncommitted growth up to stock ceiling | 1,028,096 B | 4,096 B |
| **Stock system RAM** | **16,777,216 B** | **16,777,216 B** |

The first gameplay heap row uses the nearest stable free-list sample, VBlank 12780, at the same `0x8cef5000` break. At failure, the break was `0x8cfef000`. The largest eligible free chunk measured 1,800 B. The rejected 7,680 B request attempted to grow the break by 8,192 B to `0x8cff1000`, 4 KiB beyond the stock ceiling. The combined free-byte count was 18,088 B, but scattered. Saving one 4 KiB page is only the lower bound shown by this rejected growth. Releasing a contiguous block large enough for the request can also change the outcome. Later minigun assets still require headroom.

The weapon-switch interval confirmed the new 52,920 B minigun frame array and a 1,328 B secondary frame array. At least 100,413 B of new named model allocations were live in that interval, together with an 8,192 B open-file window. The 7,680 B failing return address corresponds to the model bump-direction array in the annotated allocation trace.

### Model-family graph

This independent pointer walk follows each `CModelData` in the stock to its frames, geometry, animation and related allocations. It reaches buffers whose generic callers appear outside the model category above. Do not add these rows to the allocator table. The last readable model-stock snapshot was before the cold switch at VBlank 40020. Every attributed pointer in that snapshot survived through the failure at VBlank 40119 without a free or replacement allocation. The right column carries those verified bytes forward and shows the directly named new minigun model allocations separately. The first column's stock snapshot was taken during the opening at gameplay frame 555.

| Model family | Opening resident bytes | Verified resident bytes at failure |
| --- | ---: | ---: |
| Enemies | 605,761 | 705,894 |
| Editor models | 338,411 | 338,411 |
| Player | 252,664 | 252,664 |
| Ages / world props | 193,073 | 225,793 |
| Items | 189,665 | 200,485 |
| Lights | 58,355 | 62,747 |
| Effects | 53,206 | 87,297 |
| Plants | 48,610 | 63,514 |
| Objects | 23,570 | 25,910 |
| Other test/switch models | 25,606 | 25,606 |
| Colt | 0 | 270,558 |
| Knife | 143,042 | 0 |
| Laser | 0 | 30,381 |
| Minigun | 333,111 | At least 101,852 (1,439 existing + 100,413 new) |
| Rocket launcher | 25,271 | 212,079 |
| Single shotgun | 2,633 | 2,633 |
| **Unique reachable payload** | **2,292,978** | **At least 2,605,824** |

Other weapon families had no tracked `CModelData` payload in these snapshots. That does not include weapon textures, sounds, or gameplay entities.

## Live private filename buffers with sharedfilenames enabled

This uses the separate **filenames-only** run's opening heap snapshot at VBlank 12960. It checks that each tracked payload holds one exact NUL-terminated path, then resolves direct owner pointers from game entity property metadata, component declarations, asset stocks and the ZIP catalogue. The shared pool's strings are embedded in tagged allocations and not counted as private path strings here. Eight call sites met these checks. A generic caller often serves multiple owning classes.

| Allocation site | Private buffers | Payload | Direct owners or evidence |
| --- | ---: | ---: | --- |
| `0x8c010fa8` `CTString::operator=(const CTString&)` | 2,963 | 115,528 B | 2,304 CZipEntry, 358 CTextureData, 135 CModelData, 78 CEntityClass, 64 CSoundData, 6 archive paths, 3 CAnimData, 15 unresolved |
| `0x8c1be42e` `CTFileName(const char*,int)` | 1,136 | 41,731 B | Generated components. Largest owners CPlayerWeapons 96, CProjectile 74, CPlayerAnimator 68, CWeaponItem 64, CBasicEffect 52, CPlayer 47, CKeyItem 40 and CDevil 39 |
| `0x8c042404` `StringDuplicate` | 170 | 2,953 B | UI path values included crosshairs. Direct owning classes unresolved |
| `0x8c011338` `CTFileName::operator=(const CTString&)` | 162 | 4,780 B | 153 CZipEntry, 9 unresolved |
| `0x8c01101c` `CTFileName(const CTString&)` | 4 | 106 B | Script and console-path values |
| `0x8c220f02` `strdup_r` | 1 | 23 B | VMU/controls path value |
| `0x8c01db16` `StartSinglePlayerNewMenu` | 1 | 21 B | Selected Karnak path |
| `0x8c0486c6` streamed `CTString` | 1 | 20 B | Luxor level path |
| **Total** | **4,438** | **165,162 B** | **2,597 distinct path strings** |

The roughly 3,000-copy branch is mostly the ZIP directory and the stock asset names copied through ordinary string assignment. The 2,457 ZIP catalogue pointers and 1,136 generated component paths are separate from entity filename properties read by `operator>>(CTFileName)`. The census measures path-shaped buffers and verified direct owners. It does not imply every such path should share storage, or that the entire payload is reclaimable. The ZIP catalogue and generated component paths have earlier lifetimes than level filename properties.
