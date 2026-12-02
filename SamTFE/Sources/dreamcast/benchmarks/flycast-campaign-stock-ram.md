# Campaign stock-RAM Flycast replays

Direct level starts from a fresh boot, on Normal difficulty with standard
entity precache, packed GLdc, fast GD-ROM, original archive compression
and the `b7a3192` executable. The profile adds `lowrammodelmips=120` to
`uploadonlyshadows`, `compactrainmaps` and `compactnetricsa`. The cap
can select coarser existing world-model mips.

Values are the sampled loading and first-minute gameplay heap peaks,
relative to the stock KallistiOS ceiling `0x8cff0000`. Gameplay begins
after the opening cameras and NETRICSA clear. Each completed gameplay
window includes confirmed simulation progress. A dash in a peak field
indicates that the replay stopped before that phase.

These are isolated emulator replays. Full-level completion, transitions
between maps, and physical hardware remain to be validated.

The smaller-footprint profile also sets `smallgllists`, `lazyeffectframes`,
`streamaica`, `streamtexframes` and `shareglblocks`. A deferred-precache
replay sets `gam_iPrecachePolicy=0` before starting the session. The stored
NETRICSA tests use ZIP-stored computer images with identical extracted
content. The 80-polygon trial changes the cap in the smaller-footprint
profile and can select coarser existing mips.

## 120-polygon profile

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | World loaded, failure before gameplay, -24 KiB / — | 60 s completed, +260 KiB / +300 KiB |
| 2. Sand Canyon | World loaded, failure before gameplay, -32 KiB / — | 60 s completed, +448 KiB / +684 KiB |
| 3. Tomb of Ramses | Loading failed, -16 KiB / — | 60 s completed, +2,888 KiB / +3,548 KiB |
| 4. Valley of the Kings | Loading failed, -4 KiB / — | 60 s completed, +7,236 KiB / +7,468 KiB |
| 5. Moon Mountains | 60 s completed, -844 KiB / -804 KiB | 60 s completed, -844 KiB / -804 KiB |
| 7. Dunes | 60 s completed, -1,976 KiB / -1,812 KiB | 60 s completed, -1,976 KiB / -1,812 KiB |
| 8. Suburbs | 60 s completed, -2,176 KiB / -2,156 KiB | 60 s completed, -2,176 KiB / -2,156 KiB |

## 120-polygon profile with a smaller loading footprint

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -208 KiB / -172 KiB | 60 s completed, -208 KiB / -172 KiB |
| 2. Sand Canyon | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +340 KiB / +392 KiB |
| 4. Valley of the Kings | Loading failed, -24 KiB / — | 60 s completed, +6,836 KiB / +6,868 KiB |

## 120-polygon profile with entity precache deferred

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | Failed 1.6 s into gameplay, -560 KiB / -8 KiB | 60 s completed, +332 KiB / +664 KiB |

## Replay details

### 1. Hatshepsut (`mips120`)

**16 MiB.** Replay `campaign-01-mips120-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfea000` (-24 KiB) at vblank 30672. GLdc opaque/punch-through/translucent capacity 164/48/104 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cecb000, live 11697440 B, free 141072 B, models 121 used / 121 total, model data 2599256 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1236 KB left of 16 MB; video RAM for textures: 4555 KB used, 403 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfea000, diff 32768`

**32 MiB.** Replay `campaign-01-mips120-32`. 60 s completed.

- Loading peak `0x8d031000` (+260 KiB) at vblank 30782. GLdc opaque/punch-through/translucent capacity 240/48/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d03b000` (+300 KiB) at vblank 33449. GLdc opaque/punch-through/translucent capacity 308/48/278 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 73, 99, 100, 100, 98, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cecb000, live 11697440 B, free 141072 B, models 121 used / 121 total, model data 2599256 B`

### 2. Sand Canyon (`mips120`)

**16 MiB.** Replay `sand-mips120-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfe8000` (-32 KiB) at vblank 25889. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 64 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cf60000, live 12244936 B, free 203880 B, models 110 used / 110 total, model data 2166510 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 640 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff7000, was 0x8cfe8000, diff 61440`
- `SSDC: OUT OF MEMORY: new of 58 KB (59396 bytes) by 8c08115a`
  Allocation caller `CRenderer::RenderOneModel(CEntity&, CModelObject&, CPlacement3D const&, float, long, unsigned long)` (Engine/Rendering/RenderModels.cpp:395).

**32 MiB.** Replay `sand-mips120-32`. 60 s completed.

- Loading peak `0x8d060000` (+448 KiB) at vblank 26037. GLdc opaque/punch-through/translucent capacity 350/48/176 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d09b000` (+684 KiB) at vblank 27789. GLdc opaque/punch-through/translucent capacity 576/48/212 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 86, 100, 96, 100, 98, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cf60000, live 12244936 B, free 203880 B, models 110 used / 110 total, model data 2166510 B`

### 3. Tomb of Ramses (`mips120`)

**16 MiB.** Replay `campaign-03-mips120-16`. Loading failed.

- Loading peak `0x8cfec000` (-16 KiB) at vblank 20394. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'loading entities' 75%  (RAM: 188 KB left of 16 MB; video RAM for textures: 3098 KB used, 1860 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfec000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Allocation caller `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).

**32 MiB.** Replay `campaign-03-mips120-32`. 60 s completed.

- Loading peak `0x8d2c2000` (+2,888 KiB) at vblank 26083. GLdc opaque/punch-through/translucent capacity 130/48/152 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d367000` (+3,548 KiB) at vblank 27532. GLdc opaque/punch-through/translucent capacity 316/48/432 KiB. Draw scratch 112 KiB.
- Logged simulation speed samples during gameplay 71, 101, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8d23f000, live 15184912 B, free 274464 B, models 116 used / 116 total, model data 2641448 B`

### 4. Valley of the Kings (`mips120`)

**16 MiB.** Replay `campaign-04-mips120-16`. Loading failed.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 25406. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'loading models' 75%  (RAM: 188 KB left of 16 MB; video RAM for textures: 3205 KB used, 1753 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 2 KB (2132 bytes) by 8c04d5fa`
  Allocation caller `CStaticArray<MappingSurface>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**32 MiB.** Replay `campaign-04-mips120-32`. 60 s completed.

- Loading peak `0x8d701000` (+7,236 KiB) at vblank 35841. GLdc opaque/punch-through/translucent capacity 502/48/216 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8d73b000` (+7,468 KiB) at vblank 36799. GLdc opaque/punch-through/translucent capacity 750/48/252 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 42, 101, 100, 101, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8d5ab000, live 18834128 B, free 213344 B, models 144 used / 144 total, model data 3530956 B`

### 5. Moon Mountains (`mips120`)

**16 MiB.** Replay `moon-mips120-16`. 60 s completed.

- Loading peak `0x8cf1d000` (-844 KiB) at vblank 28941. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf27000` (-804 KiB) at vblank 29435. GLdc opaque/punch-through/translucent capacity 304/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 81, 100, 100, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce20000, live 11030576 B, free 107520 B, models 123 used / 123 total, model data 2908161 B`

**32 MiB.** Replay `moon-mips120-32`. 60 s completed.

- Loading peak `0x8cf1d000` (-844 KiB) at vblank 28941. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf27000` (-804 KiB) at vblank 29435. GLdc opaque/punch-through/translucent capacity 304/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 81, 100, 100, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce20000, live 11030576 B, free 107520 B, models 123 used / 123 total, model data 2908161 B`

### 7. Dunes (`mips120`)

**16 MiB.** Replay `campaign-07-mips120-16`. 60 s completed.

- Loading peak `0x8ce02000` (-1,976 KiB) at vblank 28896. GLdc opaque/punch-through/translucent capacity 220/48/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8ce2b000` (-1,812 KiB) at vblank 29361. GLdc opaque/punch-through/translucent capacity 280/48/304 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 13, 100, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ccf2000, live 9725120 B, free 175984 B, models 134 used / 134 total, model data 3125042 B`

**32 MiB.** Replay `campaign-07-mips120-32`. 60 s completed.

- Loading peak `0x8ce02000` (-1,976 KiB) at vblank 28896. GLdc opaque/punch-through/translucent capacity 220/48/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8ce2b000` (-1,812 KiB) at vblank 29361. GLdc opaque/punch-through/translucent capacity 280/48/304 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 13, 100, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ccf2000, live 9725120 B, free 175984 B, models 134 used / 134 total, model data 3125042 B`

### 8. Suburbs (`mips120`)

**16 MiB.** Replay `campaign-08-mips120-16`. 60 s completed.

- Loading peak `0x8cdd0000` (-2,176 KiB) at vblank 30951. GLdc opaque/punch-through/translucent capacity 204/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cdd5000` (-2,156 KiB) at vblank 31424. GLdc opaque/punch-through/translucent capacity 264/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 37, 101, 100, 100, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ccbb000, live 9499088 B, free 176736 B, models 133 used / 133 total, model data 3124344 B`

**32 MiB.** Replay `campaign-08-mips120-32`. 60 s completed.

- Loading peak `0x8cdd0000` (-2,176 KiB) at vblank 30951. GLdc opaque/punch-through/translucent capacity 204/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cdd5000` (-2,156 KiB) at vblank 31424. GLdc opaque/punch-through/translucent capacity 264/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 37, 101, 100, 100, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ccbb000, live 9499088 B, free 176736 B, models 133 used / 133 total, model data 3124344 B`

### 1. Hatshepsut (`mips120-lean`)

**16 MiB.** Replay `campaign-01-mips120-lean-16`. 60 s completed.

- Loading peak `0x8cfbc000` (-208 KiB) at vblank 30773. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfc5000` (-172 KiB) at vblank 31971. GLdc opaque/punch-through/translucent capacity 248/8/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 68, 100, 99, 101, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ce2b000, live 11071840 B, free 111312 B, models 121 used / 121 total, model data 2599256 B`

**32 MiB.** Replay `campaign-01-mips120-lean-32`. 60 s completed.

- Loading peak `0x8cfbc000` (-208 KiB) at vblank 30773. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfc5000` (-172 KiB) at vblank 31971. GLdc opaque/punch-through/translucent capacity 248/8/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 68, 100, 99, 101, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ce2b000, live 11071840 B, free 111312 B, models 121 used / 121 total, model data 2599256 B`

### 2. Sand Canyon (`mips120-lean`)

**16 MiB.** Replay `campaign-02-mips120-lean-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 25928. GLdc opaque/punch-through/translucent capacity 268/8/88 KiB. Draw scratch 64 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ceff000, live 11963800 B, free 87704 B, models 110 used / 110 total, model data 2166510 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1028 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips120-lean-32`. 60 s completed.

- Loading peak `0x8d045000` (+340 KiB) at vblank 26067. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d052000` (+392 KiB) at vblank 27945. GLdc opaque/punch-through/translucent capacity 480/8/152 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 60, 101, 99, 99, 98, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ceff000, live 11963800 B, free 87704 B, models 110 used / 110 total, model data 2166510 B`

### 4. Valley of the Kings (`mips120-lean`)

**16 MiB.** Replay `campaign-04-mips120-lean-16`. Loading failed.

- Loading peak `0x8cfea000` (-24 KiB) at vblank 26057. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'loading models' 75%  (RAM: 792 KB left of 16 MB; video RAM for textures: 3205 KB used, 1753 KB left)`
- `Out of memory. Requested sbrk_base 0x8d01d000, was 0x8cfea000, diff 208896`
- `SSDC: OUT OF MEMORY: new of 204 KB (209440 bytes) by 8c03c302`
  GCC LTO merged several four-byte `CStaticArray::New` instantiations at this address, so the concrete element type is ambiguous.

**32 MiB.** Replay `campaign-04-mips120-lean-32`. 60 s completed.

- Loading peak `0x8d69d000` (+6,836 KiB) at vblank 35864. GLdc opaque/punch-through/translucent capacity 544/8/250 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8d6a5000` (+6,868 KiB) at vblank 36796. GLdc opaque/punch-through/translucent capacity 588/8/294 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 39, 100, 100, 101, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8d4f4000, live 18202520 B, free 95384 B, models 144 used / 144 total, model data 3530956 B`

### 2. Sand Canyon (`mips120-defer`)

**16 MiB.** Replay `campaign-02-mips120-defer-16`. Failed 1.6 s into gameplay.

- Loading peak `0x8cf64000` (-560 KiB) at vblank 24331. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfee000` (-8 KiB) at vblank 24487. GLdc opaque/punch-through/translucent capacity 240/48/96 KiB. Draw scratch 64 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cdf6000, live 10746960 B, free 219104 B, models 71 used / 71 total, model data 1171412 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1892 KB left of 16 MB; video RAM for textures: 3742 KB used, 1216 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfee000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips120-defer-32`. 60 s completed.

- Loading peak `0x8d043000` (+332 KiB) at vblank 24554. GLdc opaque/punch-through/translucent capacity 350/48/188 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d096000` (+664 KiB) at vblank 24866. GLdc opaque/punch-through/translucent capacity 350/48/212 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 5, 81, 86, 95, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cdf6000, live 10746960 B, free 219104 B, models 71 used / 71 total, model data 1171412 B`
