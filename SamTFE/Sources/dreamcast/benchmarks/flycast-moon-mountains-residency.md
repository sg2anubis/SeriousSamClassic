# Moon Mountains entity precache and world-model residency

All replays used the standard `b7a3192` executable, original archive
compression, Normal difficulty, packed GLdc and fast GD-ROM.
The reference profile uses `uploadonlyshadows`, `compactrainmaps`,
and `compactnetricsa`. The model-cap trials add `lowrammodelmips=120`.
The deferred trials set the existing `gam_iPrecachePolicy` to
`PRECACHE_NONE` immediately before selecting difficulty. All profiles
retain world dictionary model preload.

Sampled heap peaks are relative to the stock KallistiOS ceiling
`0x8cff0000`. Gameplay covers 3,600 emulated vblanks after the opening
camera and NETRICSA clear, or ends at an earlier failure.

| Profile | Flycast RAM | Outcome | Loading peak | Gameplay peak |
| --- | ---: | --- | ---: | ---: |
| Reference | 16 MiB | Loading failed | -12 KiB | — |
| Reference | 32 MiB | 60 s completed | +1,892 KiB | +1,892 KiB |
| Deferred entity precache | 16 MiB | Failed 0.9 s into gameplay | -132 KiB | -132 KiB |
| Deferred entity precache | 32 MiB | 60 s completed | -132 KiB | +1,860 KiB |
| 120-polygon world-model cap | 16 MiB | 60 s completed | -844 KiB | -804 KiB |
| 120-polygon world-model cap | 32 MiB | 60 s completed | -844 KiB | -804 KiB |
| 120-polygon cap and deferred precache | 16 MiB | 60 s completed | -2,800 KiB | -808 KiB |
| 120-polygon cap and deferred precache | 32 MiB | 60 s completed | -2,800 KiB | -808 KiB |

With standard entity precache, the 120-polygon cap lowered live heap at the
post-precache checkpoint by 2,800,144 bytes and lowered the matched 32 MiB
gameplay peak by 2,696 KiB. The 16 MiB run completed the gameplay window
with 804 KiB of headroom. The cap can select coarser existing world-model
mips. Both profiles used the same executable and assets.

Deferring precache alone moved the 16 MiB failure into early gameplay. With
the cap enabled, deferral lowered the sampled gameplay peak by another
4 KiB. The cap with standard precache is the simpler tested profile.

## Reference, 16 MiB

Replay `level-matrix-moon-switches-16`.

- Loading peak `0x8cfed000` at vblank 23323. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5b000, live 11342648 B, free 37112 B, models 69 used / 69 total, model data 3186996 B`
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 1684 KB left of 16 MB; video RAM for textures: 3315 KB used, 1643 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfed000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Caller `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).

## Reference, 32 MiB

Replay `level-matrix-moon-switches-32-r2`.

- Loading peak `0x8d1c9000` at vblank 28953. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d1c9000` at vblank 29044. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5b000, live 11342648 B, free 37112 B, models 69 used / 69 total, model data 3186996 B`
- `SSDC: world model memory: after entity precache, heap break 8d0cc000, live 13830720 B, free 109040 B, models 123 used / 123 total, model data 4852941 B`
- Guest game speed samples (percent): 85, 101, 99, 100, 100, 100.

## Deferred entity precache, 16 MiB

Replay `moon-defer-entity-precache-16`.

- Loading peak `0x8cfcf000` at vblank 25214. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfcf000` at vblank 25215. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5b000, live 11342648 B, free 37112 B, models 69 used / 69 total, model data 3186996 B`
- `SSDC: world model memory: after entity precache, heap break 8ce5b000, live 11342632 B, free 37128 B, models 69 used / 69 total, model data 3186996 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1684 KB left of 16 MB; video RAM for textures: 3315 KB used, 1643 KB left)`
- `Out of memory. Requested sbrk_base 0x8d000000, was 0x8cfcf000, diff 200704`
- `SSDC: OUT OF MEMORY: new of 193 KB (198144 bytes) by 8c04b724`
  Caller `CStaticArray<ModelFrameVertex16>::New(long)` (:?).

## Deferred entity precache, 32 MiB

Replay `moon-defer-entity-precache-32`.

- Loading peak `0x8cfcf000` at vblank 25214. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8d1c1000` at vblank 26935. GLdc opaque/punch-through/translucent capacity 244/48/204 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5b000, live 11342648 B, free 37112 B, models 69 used / 69 total, model data 3186996 B`
- `SSDC: world model memory: after entity precache, heap break 8ce5b000, live 11342632 B, free 37128 B, models 69 used / 69 total, model data 3186996 B`
- Guest game speed samples (percent): 2, 0, 3, 19, 85, 95.

## 120-polygon world-model cap, 16 MiB

Replay `moon-mips120-16`.

- Loading peak `0x8cf1d000` at vblank 28941. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf27000` at vblank 29435. GLdc opaque/punch-through/translucent capacity 304/48/204 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8cbce000, live 8669536 B, free 35536 B, models 69 used / 69 total, model data 1310180 B`
- `SSDC: world model memory: after entity precache, heap break 8ce20000, live 11030576 B, free 107520 B, models 123 used / 123 total, model data 2908161 B`
- Guest game speed samples (percent): 81, 100, 100, 100, 99, 100.

## 120-polygon world-model cap, 32 MiB

Replay `moon-mips120-32`.

- Loading peak `0x8cf1d000` at vblank 28941. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf27000` at vblank 29435. GLdc opaque/punch-through/translucent capacity 304/48/204 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8cbce000, live 8669536 B, free 35536 B, models 69 used / 69 total, model data 1310180 B`
- `SSDC: world model memory: after entity precache, heap break 8ce20000, live 11030576 B, free 107520 B, models 123 used / 123 total, model data 2908161 B`
- Guest game speed samples (percent): 81, 100, 100, 100, 99, 100.

## 120-polygon cap and deferred precache, 16 MiB

Replay `moon-mips120-defer-16`.

- Loading peak `0x8cd34000` at vblank 25203. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cf26000` at vblank 26660. GLdc opaque/punch-through/translucent capacity 244/48/180 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8cbce000, live 8669536 B, free 35536 B, models 69 used / 69 total, model data 1310180 B`
- `SSDC: world model memory: after entity precache, heap break 8cbce000, live 8669520 B, free 35552 B, models 69 used / 69 total, model data 1310180 B`
- Guest game speed samples (percent): 2, 0, 3, 0, 76, 89.

## 120-polygon cap and deferred precache, 32 MiB

Replay `moon-mips120-defer-32`.

- Loading peak `0x8cd34000` at vblank 25203. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cf26000` at vblank 26660. GLdc opaque/punch-through/translucent capacity 244/48/180 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: after entity state and dictionary release, heap break 8cbce000, live 8669536 B, free 35536 B, models 69 used / 69 total, model data 1310180 B`
- `SSDC: world model memory: after entity precache, heap break 8cbce000, live 8669520 B, free 35552 B, models 69 used / 69 total, model data 1310180 B`
- Guest game speed samples (percent): 2, 0, 3, 0, 76, 89.
