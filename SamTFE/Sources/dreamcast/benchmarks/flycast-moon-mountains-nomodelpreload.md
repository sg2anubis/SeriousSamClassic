# Moon Mountains without model preload

A/B replays used the same normal Dreamcast executable from `b7a3192`, the
same original archive compression, Normal difficulty, standard entity
precache, packed GLdc, a 64 KiB game stack and fast GD-ROM. Both discs
enabled `uploadonlyshadows`, `compactrainmaps` and `compactnetricsa`.
The trial added only `nomodelpreload`, which skips the model part of the
world dictionary preload and retains the original texture preload.

Peaks are sampled heap breaks relative to the stock ceiling `0x8cff0000`.
The loading window includes the opening computer screen. Gameplay covers
3,600 emulated vblanks after the opening camera and computer clear.

| Flycast RAM | Profile | Outcome | Loading peak | Gameplay peak |
| ---: | --- | --- | ---: | ---: |
| 16 MiB | Three switches | Loading failed | -12 KiB | — |
| 16 MiB | Plus `nomodelpreload` | Loading failed | -12 KiB | — |
| 32 MiB | Three switches | 60 s completed | +1,892 KiB | +1,892 KiB |
| 32 MiB | Plus `nomodelpreload` | 60 s completed | +1,892 KiB | +1,932 KiB |

The trial used 4,630,824 fewer live heap bytes immediately after dictionary
preload. Both profiles held 69 models after loading entity state, and the
live heap difference narrowed to 328 bytes. After precache, both 32 MiB
runs held 123 models and the live heap difference was 352 bytes.

Both 16 MiB runs failed at the start of precache on the same 32,768-byte
request from `CTFileStream::Open_t`. The 32 MiB loading peak was identical.
The trial's measured gameplay peak was 40 KiB higher in this replay pair.

## 16 MiB with three switches

Replay `level-matrix-moon-switches-16`.

- Loading peak `0x8cfed000` at vblank 23323. Retained GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `SSDC: world model memory: before dictionary preload, heap break 8c909000, live 5798120 B, free 2888 B, models 7 used / 7 total, model data 20555 B`
- `SSDC: world model memory: after texture and model preload, heap break 8cd8d000, live 10449240 B, free 86744 B, models 69 used / 69 total, model data 3186996 B`
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5b000, live 11342648 B, free 37112 B, models 69 used / 69 total, model data 3186996 B`
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 1684 KB left of 16 MB; video RAM for textures: 3315 KB used, 1643 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfed000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`

## 16 MiB with `nomodelpreload` added

Replay `moon-nomodelpreload-16`.

- Loading peak `0x8cfed000` at vblank 23386. Retained GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `SSDC: world model memory: before dictionary preload, heap break 8c909000, live 5798120 B, free 2888 B, models 7 used / 7 total, model data 20555 B`
- `SSDC: world model memory: after texture-only preload, heap break 8c92b000, live 5818416 B, free 121856 B, models 7 used / 7 total, model data 20555 B`
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5a000, live 11342320 B, free 33344 B, models 69 used / 69 total, model data 3186996 B`
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 1688 KB left of 16 MB; video RAM for textures: 3315 KB used, 1643 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfed000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`

## 32 MiB with three switches

Replay `level-matrix-moon-switches-32-r2`.

- Loading peak `0x8d1c9000` at vblank 28953. Retained GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d1c9000` at vblank 29044. Retained GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: before dictionary preload, heap break 8c909000, live 5798120 B, free 2888 B, models 7 used / 7 total, model data 20555 B`
- `SSDC: world model memory: after texture and model preload, heap break 8cd8d000, live 10449240 B, free 86744 B, models 69 used / 69 total, model data 3186996 B`
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5b000, live 11342648 B, free 37112 B, models 69 used / 69 total, model data 3186996 B`
- `SSDC: world model memory: after entity precache, heap break 8d0cc000, live 13830720 B, free 109040 B, models 123 used / 123 total, model data 4852941 B`

## 32 MiB with `nomodelpreload` added

Replay `moon-nomodelpreload-32`.

- Loading peak `0x8d1c9000` at vblank 29012. Retained GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d1d3000` at vblank 29506. Retained GLdc opaque/punch-through/translucent capacity 304/48/204 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: before dictionary preload, heap break 8c909000, live 5798120 B, free 2888 B, models 7 used / 7 total, model data 20555 B`
- `SSDC: world model memory: after texture-only preload, heap break 8c92b000, live 5818416 B, free 121856 B, models 7 used / 7 total, model data 20555 B`
- `SSDC: world model memory: after entity state and dictionary release, heap break 8ce5a000, live 11342320 B, free 33344 B, models 69 used / 69 total, model data 3186996 B`
- `SSDC: world model memory: after entity precache, heap break 8d0cc000, live 13830368 B, free 109392 B, models 123 used / 123 total, model data 4852941 B`
