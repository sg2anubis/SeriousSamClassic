# Flycast memory matrix for five campaign levels

Source commit `b7a31924e613c8cddb3a11666dbb5f04d8f5e03d` from `dreamcast-merged`.

## Test setup

- Each case cold-boots Flycast in 16 MiB or 32 MiB mode and starts a new Normal-difficulty session directly on the specified campaign world. The guest session log confirms the level. All runs use fast GD-ROM, the original archive compression, default entity precache, a 64 KiB game stack, LTO, and vendored GLdc with 32-byte packed polygon records.
- `default` means there is no `DCOPTS.TXT`; `switches` contains only `uploadonlyshadows`, `compactrainmaps`, and `compactnetricsa`.
- The stock KallistiOS heap ceiling is `0x8cff0000`. The peak columns show the largest sampled successful heap break in each window relative to that address. KallistiOS rejects an extension reaching the ceiling, so the failing request can exceed the reported heap peak. GLdc capacities give retained buffer storage at the peak, in opaque/punch-through/translucent order.
- The loading window begins at difficulty selection and includes world loading, precache, opening cameras and any initial NETRICSA dialog. The gameplay window begins once the world is rendering with the opening camera and NETRICSA clear. It covers the next 3,600 emulated vblanks, or ends at an earlier failure. No gameplay peak is shown when the run failed before that window.
- The normal executable supplies all outcome and heap peak columns. A second executable built with `DC_ALLOC_TRACE=ON` attributes the largest recorded live requests and aggregate call sites at its own corresponding phase peaks. The 8,192-entry trace ring adds 128 KiB of guest BSS; the entire loaded image is 131,660 bytes larger. This can shift a failure or peak. Allocation sizes are requested bytes and exclude allocator overhead and fragmentation. LTO can fold identical allocation routines into one symbol, so a template symbol without a source location can cover more than one type.
- The initial host replay could start its gameplay timer before NETRICSA opened. A corrected replay waits for rendered frames to advance and checks the computer state through its transition. The gameplay comparisons use this corrected replay when needed.

## Normal-build results

| Level | DCOPTS | RAM | Outcome | Loading peak | Gameplay peak |
| --- | --- | ---: | --- | ---: | ---: |
| Sand Canyon | default | 16 MiB | Loading failed | -100 KiB | — |
| Sand Canyon | default | 32 MiB | 60 s completed | +3,268 KiB | +3,096 KiB |
| Sand Canyon | switches | 16 MiB | Loading failed | -100 KiB | — |
| Sand Canyon | switches | 32 MiB | 60 s completed | +2,736 KiB | +2,992 KiB |
| Moon Mountains | default | 16 MiB | Loading failed | -12 KiB | — |
| Moon Mountains | default | 32 MiB | 60 s completed | +2,876 KiB | +2,432 KiB |
| Moon Mountains | switches | 16 MiB | Loading failed | -12 KiB | — |
| Moon Mountains | switches | 32 MiB | 60 s completed | +1,892 KiB | +1,892 KiB |
| Karnak | default | 16 MiB | Loading failed | -108 KiB | — |
| Karnak | default | 32 MiB | 60 s completed | +16,092 KiB | +16,320 KiB |
| Karnak | switches | 16 MiB | Loading failed | -108 KiB | — |
| Karnak | switches | 32 MiB | 60 s completed | +15,604 KiB | +16,328 KiB |
| Sacred Yards | default | 16 MiB | Loading failed | -4 KiB | — |
| Sacred Yards | default | 32 MiB | 60 s completed | +8,076 KiB | +7,968 KiB |
| Sacred Yards | switches | 16 MiB | Loading failed | -4 KiB | — |
| Sacred Yards | switches | 32 MiB | 60 s completed | +7,684 KiB | +7,684 KiB |
| The Great Pyramid | default | 16 MiB | Loading failed | -4 KiB | — |
| The Great Pyramid | default | 32 MiB | 60 s completed | +6,472 KiB | +6,416 KiB |
| The Great Pyramid | switches | 16 MiB | Loading failed | -4 KiB | — |
| The Great Pyramid | switches | 32 MiB | 60 s completed | +5,772 KiB | +5,908 KiB |

## Sand Canyon, default, 16 MiB

- Outcome: Loading failed (level-matrix-sand-default-16).
- Loading peak: `0x8cfd7000` (-100 KiB) at vblank 20552. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'preparing world' 60%  (RAM: 668 KB left of 16 MB; video RAM for textures: 3184 KB used, 1774 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfcc000, diff 147456`
- `SSDC: OUT OF MEMORY: new of 144 KB (147456 bytes) by 8c1a79f0`
  Caller: `CEntity::FindCollisionInfo()` (Engine/Entities/Entity.cpp:1722).
- Allocation trace: Loading failed (level-matrix-trace-sand-default-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 20557 (-52 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,959,748 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,282,004 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,258,464 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 618,808 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 568,748 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 709,584 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 684,996 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 374,352 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 316,292 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## Sand Canyon, default, 32 MiB

- Outcome: 60 s completed (level-matrix-sand-default-32-r3).
- Guest simulation speed samples during gameplay: 35, 101, 99, 93, 100, 99 percent.
- Loading peak: `0x8d321000` (+3,268 KiB) at vblank 26136. Opaque/punch-through/translucent list capacities: 370/48/176 KiB. Draw scratch: 80 KiB.
- Gameplay peak: `0x8d2f6000` (+3,096 KiB) at vblank 28301. Opaque/punch-through/translucent list capacities: 596/48/212 KiB. Draw scratch: 80 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-sand-default-32-r3). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 26141 (+3,400 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,959,748 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,626,552 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,258,464 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 1,136,768 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 770,744 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 709,584 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 684,996 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 374,352 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:920).
- 316,292 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).


Gameplay trace peak at vblank 28071 (+3,140 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,959,748 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,626,568 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,258,464 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 1,136,768 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 770,744 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 709,584 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 684,996 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 374,352 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 316,292 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 294,912 B in `CWorld::AddEntityToCollisionGrid(CEntity*, AABBox<float, 3> const&)` (Engine/World/WorldCollisionGrid.cpp:316).


## Sand Canyon, switches, 16 MiB

- Outcome: Loading failed (level-matrix-sand-switches-16).
- Loading peak: `0x8cfd7000` (-100 KiB) at vblank 20549. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'preparing world' 60%  (RAM: 668 KB left of 16 MB; video RAM for textures: 3184 KB used, 1774 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfcc000, diff 147456`
- `SSDC: OUT OF MEMORY: new of 144 KB (147456 bytes) by 8c1a79f0`
  Caller: `CEntity::FindCollisionInfo()` (Engine/Entities/Entity.cpp:1722).
- Allocation trace: Loading failed (level-matrix-trace-sand-switches-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 20551 (-52 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,959,748 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,282,004 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,258,464 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 618,808 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 568,748 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 709,584 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 684,996 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 374,352 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 316,292 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## Sand Canyon, switches, 32 MiB

- Outcome: 60 s completed (level-matrix-sand-switches-32-r3).
- Guest simulation speed samples during gameplay: 85, 99, 97, 99, 98, 101 percent.
- Loading peak: `0x8d29c000` (+2,736 KiB) at vblank 26041. Opaque/punch-through/translucent list capacities: 370/48/176 KiB. Draw scratch: 80 KiB.
- Gameplay peak: `0x8d2dc000` (+2,992 KiB) at vblank 27800. Opaque/punch-through/translucent list capacities: 630/48/212 KiB. Draw scratch: 80 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-sand-switches-32-r3). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 26043 (+2,860 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,959,748 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,626,552 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,258,464 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 1,136,768 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 770,744 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 709,584 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 684,996 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 374,352 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 316,292 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 294,912 B in `CWorld::AddEntityToCollisionGrid(CEntity*, AABBox<float, 3> const&)` (Engine/World/WorldCollisionGrid.cpp:316).


Gameplay trace peak at vblank 27768 (+3,060 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,959,748 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,626,588 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,258,464 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 1,136,768 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 770,744 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 709,584 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 684,996 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 374,352 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 316,292 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 294,912 B in `CWorld::AddEntityToCollisionGrid(CEntity*, AABBox<float, 3> const&)` (Engine/World/WorldCollisionGrid.cpp:316).


## Moon Mountains, default, 16 MiB

- Outcome: Loading failed (level-matrix-moon-default-16).
- Loading peak: `0x8cfed000` (-12 KiB) at vblank 23320. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 1684 KB left of 16 MB; video RAM for textures: 3315 KB used, 1643 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfed000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Caller: `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).
- Allocation trace: Loading failed (level-matrix-trace-moon-default-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 23261 (-8 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,652,076 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,332,472 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,245,736 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 771,568 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 741,936 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).

**Individual requests**

- 402,672 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 323,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).


## Moon Mountains, default, 32 MiB

- Outcome: 60 s completed (level-matrix-moon-default-32-r2).
- Guest simulation speed samples during gameplay: 67, 101, 100, 100, 100, 100 percent.
- Loading peak: `0x8d2bf000` (+2,876 KiB) at vblank 29054. Opaque/punch-through/translucent list capacities: 244/48/168 KiB. Draw scratch: 128 KiB.
- Gameplay peak: `0x8d250000` (+2,432 KiB) at vblank 29511. Opaque/punch-through/translucent list capacities: 304/48/204 KiB. Draw scratch: 128 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-moon-default-32). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 29069 (+3,004 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,987,212 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,478,056 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,245,736 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 943,912 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 907,060 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 402,672 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:920).
- 323,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


Gameplay trace peak at vblank 29525 (+2,564 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,987,192 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,478,056 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,245,736 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 943,912 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 907,060 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 402,672 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 323,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).


## Moon Mountains, switches, 16 MiB

- Outcome: Loading failed (level-matrix-moon-switches-16).
- Loading peak: `0x8cfed000` (-12 KiB) at vblank 23323. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 1684 KB left of 16 MB; video RAM for textures: 3315 KB used, 1643 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfed000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Caller: `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).
- Allocation trace: Loading failed (level-matrix-trace-moon-switches-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 23257 (-8 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,652,076 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,332,472 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,245,736 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 771,568 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 741,936 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).

**Individual requests**

- 402,672 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 323,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).


## Moon Mountains, switches, 32 MiB

- Outcome: 60 s completed (level-matrix-moon-switches-32-r2).
- Guest simulation speed samples during gameplay: 85, 101, 99, 100, 100, 100 percent.
- Loading peak: `0x8d1c9000` (+1,892 KiB) at vblank 28953. Opaque/punch-through/translucent list capacities: 244/48/168 KiB. Draw scratch: 128 KiB.
- Gameplay peak: `0x8d1c9000` (+1,892 KiB) at vblank 29044. Opaque/punch-through/translucent list capacities: 244/48/168 KiB. Draw scratch: 128 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-moon-switches-32). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 28961 (+2,020 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,987,212 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,478,056 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,245,736 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 943,912 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 907,060 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 402,672 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 323,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).


Gameplay trace peak at vblank 29412 (+2,060 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 1,987,192 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,478,056 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,245,736 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 943,912 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 907,060 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 402,672 B in `CStaticArray<BSPNode<double, 3> >::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 9)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 323,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).


## Karnak, default, 16 MiB

- Outcome: Loading failed (level-matrix-karnak-default-16).
- Loading peak: `0x8cfd5000` (-108 KiB) at vblank 15816. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'loading models' 25%  (RAM: 448 KB left of 16 MB; video RAM for textures: 2726 KB used, 2232 KB left)`
- `Out of memory. Requested sbrk_base 0x8cffa000, was 0x8cfd5000, diff 151552`
- `SSDC: OUT OF MEMORY: new of 144 KB (147840 bytes) by 8c03c302`
  Caller: `CStaticArray<CActiveSector>::New(long)` (??:?).
- Allocation trace: Loading failed (level-matrix-trace-karnak-default-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 15815 (-4 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,240,792 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,583,848 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:312 (discriminator 1)).
- 977,069 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:327).
- 708,900 B in `CBrushVertex::CBrushVertex()` (Engine/Brushes/Brush.h:56 (discriminator 3)).
- 568,996 B in `CStaticArray<CActiveSector>::New(long)` (??:?).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 104,448 B in `named_array_init` (External/GLdc/containers/named_array.c:24 (discriminator 1)).
- 98,336 B in `allocate_block` (External/GLdc/GL/polygon_list.c:56).
- 98,336 B in `allocate_block` (External/GLdc/GL/polygon_list.c:56).


## Karnak, default, 32 MiB

- Outcome: 60 s completed (level-matrix-karnak-default-32-r2).
- Guest simulation speed samples during gameplay: 22, 100, 100, 100, 94, 72 percent.
- Loading peak: `0x8dfa7000` (+16,092 KiB) at vblank 40138. Opaque/punch-through/translucent list capacities: 166/48/124 KiB. Draw scratch: 96 KiB.
- Gameplay peak: `0x8dfe0000` (+16,320 KiB) at vblank 41951. Opaque/punch-through/translucent list capacities: 682/48/200 KiB. Draw scratch: 112 KiB.
- Allocation trace: Failed 29.6 s into gameplay (level-matrix-trace-karnak-default-32-r2). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 40144 (+16,216 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,240,792 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 3,021,024 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,289,824 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,583,848 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:312 (discriminator 1)).
- 1,488,984 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:920).
- 296,820 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).


Gameplay trace peak at vblank 41821 (+16,364 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,240,792 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 3,022,948 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,289,824 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,583,848 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:312 (discriminator 1)).
- 1,488,984 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 296,820 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).


## Karnak, switches, 16 MiB

- Outcome: Loading failed (level-matrix-karnak-switches-16).
- Loading peak: `0x8cfd5000` (-108 KiB) at vblank 15805. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'loading models' 25%  (RAM: 448 KB left of 16 MB; video RAM for textures: 2726 KB used, 2232 KB left)`
- `Out of memory. Requested sbrk_base 0x8cffa000, was 0x8cfd5000, diff 151552`
- `SSDC: OUT OF MEMORY: new of 144 KB (147840 bytes) by 8c03c302`
  Caller: `CStaticArray<CActiveSector>::New(long)` (??:?).
- Allocation trace: Loading failed (level-matrix-trace-karnak-switches-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 15811 (-4 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,240,792 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,583,848 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:312 (discriminator 1)).
- 977,069 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:327).
- 708,900 B in `CBrushVertex::CBrushVertex()` (Engine/Brushes/Brush.h:56 (discriminator 3)).
- 568,996 B in `CStaticArray<CActiveSector>::New(long)` (??:?).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 104,448 B in `named_array_init` (External/GLdc/containers/named_array.c:24 (discriminator 1)).
- 98,336 B in `allocate_block` (External/GLdc/GL/polygon_list.c:56).
- 98,336 B in `allocate_block` (External/GLdc/GL/polygon_list.c:56).


## Karnak, switches, 32 MiB

- Outcome: 60 s completed (level-matrix-karnak-switches-32-r2).
- Guest simulation speed samples during gameplay: 43, 100, 99, 100, 91, 75 percent.
- Loading peak: `0x8df2d000` (+15,604 KiB) at vblank 40023. Opaque/punch-through/translucent list capacities: 166/48/124 KiB. Draw scratch: 96 KiB.
- Gameplay peak: `0x8dfe2000` (+16,328 KiB) at vblank 42075. Opaque/punch-through/translucent list capacities: 794/48/200 KiB. Draw scratch: 112 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-karnak-switches-32-r2). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 40041 (+15,728 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,240,792 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 3,021,024 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,289,824 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,583,848 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:312 (discriminator 1)).
- 1,488,984 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 296,820 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).


Gameplay trace peak at vblank 42004 (+16,248 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,240,792 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 3,023,368 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,289,824 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,583,848 B in `CBrushShadowMap::ReadLayers_t(CTStream*)` (Engine/Brushes/BrushShadows.cpp:312 (discriminator 1)).
- 1,488,984 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 296,820 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).


## Sacred Yards, default, 16 MiB

- Outcome: Loading failed (level-matrix-sacred-default-16).
- Loading peak: `0x8cfef000` (-4 KiB) at vblank 23433. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'loading models' 75%  (RAM: 292 KB left of 16 MB; video RAM for textures: 3108 KB used, 1850 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 0 KB (420 bytes) by 8c04d560`
  Caller: `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).
- Allocation trace: Loading failed (level-matrix-trace-sacred-default-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 23168 (-4 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 2,607,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,795,104 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 841,536 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 651,932 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 614,096 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 147,840 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## Sacred Yards, default, 32 MiB

- Outcome: 60 s completed (level-matrix-sacred-default-32-r2).
- Guest simulation speed samples during gameplay: 55, 99, 101, 100, 99, 100 percent.
- Loading peak: `0x8d7d3000` (+8,076 KiB) at vblank 34518. Opaque/punch-through/translucent list capacities: 254/48/184 KiB. Draw scratch: 96 KiB.
- Gameplay peak: `0x8d7b8000` (+7,968 KiB) at vblank 35537. Opaque/punch-through/translucent list capacities: 562/48/232 KiB. Draw scratch: 96 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-sacred-default-32). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 34532 (+8,208 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 2,731,812 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,607,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 2,123,928 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,381,444 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,337,952 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:920).
- 291,816 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).


Gameplay trace peak at vblank 35493 (+8,088 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 2,733,656 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,607,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 2,123,928 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,381,444 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,337,952 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 291,816 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## Sacred Yards, switches, 16 MiB

- Outcome: Loading failed (level-matrix-sacred-switches-16).
- Loading peak: `0x8cfef000` (-4 KiB) at vblank 23429. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'loading models' 75%  (RAM: 292 KB left of 16 MB; video RAM for textures: 3108 KB used, 1850 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 0 KB (420 bytes) by 8c04d560`
  Caller: `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).
- Allocation trace: Loading failed (level-matrix-trace-sacred-switches-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 23167 (-4 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 2,607,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,795,104 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 841,536 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 651,932 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 614,096 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 147,840 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## Sacred Yards, switches, 32 MiB

- Outcome: 60 s completed (level-matrix-sacred-switches-32-r2).
- Guest simulation speed samples during gameplay: 72, 100, 100, 100, 100, 100 percent.
- Loading peak: `0x8d771000` (+7,684 KiB) at vblank 34424. Opaque/punch-through/translucent list capacities: 254/48/176 KiB. Draw scratch: 96 KiB.
- Gameplay peak: `0x8d771000` (+7,684 KiB) at vblank 34515. Opaque/punch-through/translucent list capacities: 254/48/176 KiB. Draw scratch: 96 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-sacred-switches-32). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 34433 (+7,808 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 2,731,812 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,607,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 2,123,928 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,381,444 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,337,952 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 291,816 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).


Gameplay trace peak at vblank 34524 (+7,808 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 2,731,812 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 2,607,012 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 2,123,928 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,381,444 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,337,952 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:1044 (discriminator 1)).
- 291,816 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).


## The Great Pyramid, default, 16 MiB

- Outcome: Loading failed (level-matrix-pyramid-default-16).
- Loading peak: `0x8cfef000` (-4 KiB) at vblank 25679. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'loading entities' 0%  (RAM: 164 KB left of 16 MB; video RAM for textures: 3439 KB used, 1519 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Caller: `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).
- Allocation trace: Loading failed (level-matrix-trace-pyramid-default-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 25633 (-4 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,162,168 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,152,388 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 636,404 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 619,784 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 579,992 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 1,749,184 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 296,820 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## The Great Pyramid, default, 32 MiB

- Outcome: 60 s completed (level-matrix-pyramid-default-32-r3).
- Guest simulation speed samples during gameplay: 88, 100, 100, 100, 100, 100 percent.
- Loading peak: `0x8d642000` (+6,472 KiB) at vblank 40217. Opaque/punch-through/translucent list capacities: 338/48/184 KiB. Draw scratch: 96 KiB.
- Gameplay peak: `0x8d634000` (+6,416 KiB) at vblank 41098. Opaque/punch-through/translucent list capacities: 426/48/258 KiB. Draw scratch: 96 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-pyramid-default-32-r3). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 40220 (+6,604 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,410,108 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,764,664 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,177,376 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,152,388 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,150,688 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 1,749,184 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 349,524 B in `CTextureData::Read_t(CTStream*)` (Engine/Graphics/Texture.cpp:920).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).


Gameplay trace peak at vblank 41112 (+6,548 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,409,064 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,764,664 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,177,376 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,152,388 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,150,688 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 1,749,184 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## The Great Pyramid, switches, 16 MiB

- Outcome: Loading failed (level-matrix-pyramid-switches-16).
- Loading peak: `0x8cfef000` (-4 KiB) at vblank 25673. Opaque/punch-through/translucent list capacities: 96/48/96 KiB. Draw scratch: 16 KiB.
- `Last stage: SSDC: loading 'loading entities' 0%  (RAM: 164 KB left of 16 MB; video RAM for textures: 3439 KB used, 1519 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Caller: `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).
- Allocation trace: Loading failed (level-matrix-trace-pyramid-switches-16). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 25630 (-4 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,162,168 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,152,388 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 636,404 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 619,784 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 579,992 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 1,749,184 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 296,820 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


## The Great Pyramid, switches, 32 MiB

- Outcome: 60 s completed (level-matrix-pyramid-switches-32-r3).
- Guest simulation speed samples during gameplay: 41, 98, 101, 99, 100, 99 percent.
- Loading peak: `0x8d593000` (+5,772 KiB) at vblank 40116. Opaque/punch-through/translucent list capacities: 338/48/184 KiB. Draw scratch: 96 KiB.
- Gameplay peak: `0x8d5b5000` (+5,908 KiB) at vblank 40585. Opaque/punch-through/translucent list capacities: 426/48/258 KiB. Draw scratch: 96 KiB.
- Allocation trace: 60 s completed (level-matrix-trace-pyramid-switches-32-r3). Lost records / unmatched frees / duplicate live addresses: 0/0/0.

Loading trace peak at vblank 40123 (+5,896 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,410,108 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,764,664 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,177,376 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,152,388 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,150,688 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 1,749,184 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).


Gameplay trace peak at vblank 40594 (+6,016 KiB). Largest live call-site totals and individual requests are below.

**Call-site totals**

- 3,409,064 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 1,764,664 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,177,376 B in `CStaticArray<ModelPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 1,152,388 B in `CStaticArray<CBrushPolygon>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 4)).
- 1,150,688 B in `ModelTextureVertex::ModelTextureVertex()` (Engine/Models/Model.cpp:616).

**Individual requests**

- 1,749,184 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 201,488 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
- 198,144 B in `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).
- 196,608 B in `AV_MEMCPY4` (External/GLdc/containers/aligned_vector.h:37).
- 155,736 B in `CStaticArray<CActiveSector>::New(long)` (??:?).
