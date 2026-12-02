# Dreamcast compact model polygon references

The Valley of the Kings trace observed 1,433,712 live bytes in eight-byte
arrays at entry, including model polygon references. GCC LTO gives
these array allocators the same address. The new Dreamcast
representation stores the transformed and texture indices in four
bytes per reference instead of eight. A separately allocated wide pair
preserves indices outside the compact range. The on-disc model format
still writes two 32-bit indices, and the retained mip geometry is identical.

The stock content scan read 594,672 polygon references across 885 mips in
359 `.mdl` archive entries. The largest transformed index was 1,460 and
the largest texture index was 1,532. A host check exercised both compact
and wide values, including wide sharing, remapping, growth and destruction.

These are matched Normal direct-level replays with packed GLdc, fast GD-ROM,
standard precache, the smaller loading profile, original archive compression
and a 120-polygon cap. The baseline executable is `b7a3192`. The candidate
adds only the model reference change. The loaded image grows by 2,552 B.

Peaks are relative to `0x8cff0000`. Changes are candidate minus baseline.

| Level | RAM | Baseline outcome and loading / gameplay | Compact outcome and loading / gameplay | Peak change | Gameplay frames baseline / compact |
| --- | ---: | --- | --- | --- | ---: |
| Hatshepsut | 16 MiB | 60 s completed, -208 KiB / -172 KiB | 60 s completed, -408 KiB / -408 KiB | -200 KiB / -236 KiB | 419 / 418 |
| Hatshepsut | 32 MiB | 60 s completed, -208 KiB / -172 KiB | 60 s completed, -408 KiB / -408 KiB | -200 KiB / -236 KiB | 419 / 418 |
| Sand Canyon | 16 MiB | World loaded, failure before gameplay, -4 KiB / — | World loaded, failure before gameplay, -12 KiB / — | -8 KiB / — | — / — |
| Sand Canyon | 32 MiB | 60 s completed, +340 KiB / +392 KiB | 60 s completed, +160 KiB / +184 KiB | -180 KiB / -208 KiB | 414 / 415 |
| Valley of the Kings | 16 MiB | Loading failed, -24 KiB / — | Loading failed, -176 KiB / — | -152 KiB / — | — / — |
| Valley of the Kings | 32 MiB | 60 s completed, +6,836 KiB / +6,868 KiB | 60 s completed, +6,568 KiB / +6,588 KiB | -268 KiB / -280 KiB | 1154 / 1155 |
| Metropolis | 16 MiB | Loading failed, -4 KiB / — | Loading failed, -56 KiB / — | -52 KiB / — | — / — |
| Metropolis | 32 MiB | 60 s completed, +1,920 KiB / +1,920 KiB | 60 s completed, +1,596 KiB / +1,596 KiB | -324 KiB / -324 KiB | 1712 / 1712 |
| Alley of the Sphinxes | 16 MiB | World loaded, failure before gameplay, -16 KiB / — | Failed 0.2 s into gameplay, -120 KiB / -56 KiB | -104 KiB / — | — / — |
| Alley of the Sphinxes | 32 MiB | 60 s completed, +956 KiB / +960 KiB | 60 s completed, +624 KiB / +692 KiB | -332 KiB / -268 KiB | 327 / 329 |

## Hatshepsut, 16 MiB

Recordings `campaign-01-mips120-lean-16` and `campaign-01-mips120-modelrefs-16`.

- Before dictionary preload. Heap break `0x8c8f3000` to `0x8c8f3000`. Live allocations 5,706,472 B to 5,705,144 B (-1,328 B).
- After entity state and dictionary release. Heap break `0x8ccb0000` to `0x8cc8f000`. Live allocations 9,591,648 B to 9,452,296 B (-139,352 B).
- After entity precache. Heap break `0x8ce2b000` to `0x8cdfc000`. Live allocations 11,071,840 B to 10,876,240 B (-195,600 B).
- Baseline loading peak `0x8cfbc000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Baseline gameplay peak `0x8cfc5000`. GLdc list capacities 248/8/260 KiB and draw scratch 80 KiB.
- Compact loading peak `0x8cf8a000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Compact gameplay peak `0x8cf8a000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.

## Hatshepsut, 32 MiB

Recordings `campaign-01-mips120-lean-32` and `campaign-01-mips120-modelrefs-32`.

- Before dictionary preload. Heap break `0x8c8f3000` to `0x8c8f3000`. Live allocations 5,706,472 B to 5,705,144 B (-1,328 B).
- After entity state and dictionary release. Heap break `0x8ccb0000` to `0x8cc8f000`. Live allocations 9,591,648 B to 9,452,296 B (-139,352 B).
- After entity precache. Heap break `0x8ce2b000` to `0x8cdfc000`. Live allocations 11,071,840 B to 10,876,240 B (-195,600 B).
- Baseline loading peak `0x8cfbc000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Baseline gameplay peak `0x8cfc5000`. GLdc list capacities 248/8/260 KiB and draw scratch 80 KiB.
- Compact loading peak `0x8cf8a000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Compact gameplay peak `0x8cf8a000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.

## Sand Canyon, 16 MiB

Recordings `campaign-02-mips120-lean-16` and `campaign-02-mips120-modelrefs-16`.

- Before dictionary preload. Heap break `0x8ca26000` to `0x8ca26000`. Live allocations 6,962,216 B to 6,960,784 B (-1,432 B).
- After entity state and dictionary release. Heap break `0x8cdb4000` to `0x8cd9b000`. Live allocations 10,476,768 B to 10,369,584 B (-107,184 B).
- After entity precache. Heap break `0x8ceff000` to `0x8ced3000`. Live allocations 11,963,800 B to 11,781,448 B (-182,352 B).
- Baseline loading peak `0x8cfef000`. GLdc list capacities 268/8/88 KiB and draw scratch 64 KiB.
- Baseline `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1028 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- Baseline `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- Baseline `GLdc: cannot allocate 8224 B for a polygon block`
- Compact loading peak `0x8cfed000`. GLdc list capacities 366/8/112 KiB and draw scratch 80 KiB.
- Compact `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1204 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- Compact `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfed000, diff 12288`
- Compact `GLdc: cannot allocate 12320 B for a polygon block`

## Sand Canyon, 32 MiB

Recordings `campaign-02-mips120-lean-32` and `campaign-02-mips120-modelrefs-32`.

- Before dictionary preload. Heap break `0x8ca26000` to `0x8ca26000`. Live allocations 6,962,216 B to 6,960,784 B (-1,432 B).
- After entity state and dictionary release. Heap break `0x8cdb4000` to `0x8cd9b000`. Live allocations 10,476,768 B to 10,369,584 B (-107,184 B).
- After entity precache. Heap break `0x8ceff000` to `0x8ced3000`. Live allocations 11,963,800 B to 11,781,448 B (-182,352 B).
- Baseline loading peak `0x8d045000`. GLdc list capacities 378/8/184 KiB and draw scratch 80 KiB.
- Baseline gameplay peak `0x8d052000`. GLdc list capacities 480/8/152 KiB and draw scratch 80 KiB.
- Compact loading peak `0x8d018000`. GLdc list capacities 378/8/184 KiB and draw scratch 80 KiB.
- Compact gameplay peak `0x8d01e000`. GLdc list capacities 484/8/148 KiB and draw scratch 80 KiB.

## Valley of the Kings, 16 MiB

Recordings `campaign-04-mips120-lean-16` and `campaign-04-mips120-modelrefs-16`.

- Before dictionary preload. Heap break `0x8cd38000` to `0x8cd39000`. Live allocations 10,185,640 B to 10,184,008 B (-1,632 B).
- Baseline loading peak `0x8cfea000`. GLdc list capacities 32/8/32 KiB and draw scratch 16 KiB.
- Baseline `Last stage: SSDC: loading 'loading models' 75%  (RAM: 792 KB left of 16 MB; video RAM for textures: 3205 KB used, 1753 KB left)`
- Baseline `Out of memory. Requested sbrk_base 0x8d01d000, was 0x8cfea000, diff 208896`
- Baseline `SSDC: OUT OF MEMORY: new of 204 KB (209440 bytes) by 8c03c302`
- Compact loading peak `0x8cfc4000`. GLdc list capacities 32/8/32 KiB and draw scratch 16 KiB.
- Compact `Last stage: SSDC: loading 'loading models' 75%  (RAM: 888 KB left of 16 MB; video RAM for textures: 3205 KB used, 1753 KB left)`
- Compact `Out of memory. Requested sbrk_base 0x8cff7000, was 0x8cfc4000, diff 208896`
- Compact `SSDC: OUT OF MEMORY: new of 204 KB (209440 bytes) by 8c03bbe6`

## Valley of the Kings, 32 MiB

Recordings `campaign-04-mips120-lean-32` and `campaign-04-mips120-modelrefs-32`.

- Before dictionary preload. Heap break `0x8cd38000` to `0x8cd39000`. Live allocations 10,185,640 B to 10,184,008 B (-1,632 B).
- After entity state and dictionary release. Heap break `0x8d320000` to `0x8d2f6000`. Live allocations 16,093,464 B to 15,921,040 B (-172,424 B).
- After entity precache. Heap break `0x8d4f4000` to `0x8d4b2000`. Live allocations 18,202,520 B to 17,928,864 B (-273,656 B).
- Baseline loading peak `0x8d69d000`. GLdc list capacities 544/8/250 KiB and draw scratch 96 KiB.
- Baseline gameplay peak `0x8d6a5000`. GLdc list capacities 588/8/294 KiB and draw scratch 96 KiB.
- Compact loading peak `0x8d65a000`. GLdc list capacities 544/8/250 KiB and draw scratch 96 KiB.
- Compact gameplay peak `0x8d65f000`. GLdc list capacities 588/8/294 KiB and draw scratch 96 KiB.

## Metropolis, 16 MiB

Recordings `campaign-10-mips120-lean-16` and `campaign-10-mips120-modelrefs-16`.

- Before dictionary preload. Heap break `0x8c8ea000` to `0x8c8eb000`. Live allocations 5,671,920 B to 5,670,592 B (-1,328 B).
- After entity state and dictionary release. Heap break `0x8cd90000` to `0x8cd6e000`. Live allocations 10,483,216 B to 10,340,776 B (-142,440 B).
- Baseline loading peak `0x8cfef000`. GLdc list capacities 32/8/32 KiB and draw scratch 16 KiB.
- Baseline `Last stage: SSDC: loading 'precaching' 0%  (RAM: 2496 KB left of 16 MB; video RAM for textures: 3360 KB used, 1598 KB left)`
- Baseline `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- Baseline `SSDC: OUT OF MEMORY: new of 3 KB (3072 bytes) by 8c03c3ac`
- Compact loading peak `0x8cfe2000`. GLdc list capacities 32/8/32 KiB and draw scratch 16 KiB.
- Compact `Last stage: SSDC: loading 'precaching' 0%  (RAM: 2632 KB left of 16 MB; video RAM for textures: 3360 KB used, 1598 KB left)`
- Compact `Out of memory. Requested sbrk_base 0x8cff7000, was 0x8cfe2000, diff 86016`

## Metropolis, 32 MiB

Recordings `campaign-10-mips120-lean-32` and `campaign-10-mips120-modelrefs-32`.

- Before dictionary preload. Heap break `0x8c8ea000` to `0x8c8eb000`. Live allocations 5,671,920 B to 5,670,592 B (-1,328 B).
- After entity state and dictionary release. Heap break `0x8cd90000` to `0x8cd6e000`. Live allocations 10,483,216 B to 10,340,776 B (-142,440 B).
- After entity precache. Heap break `0x8d0be000` to `0x8d06e000`. Live allocations 13,781,776 B to 13,454,376 B (-327,400 B).
- Baseline loading peak `0x8d1d0000`. GLdc list capacities 212/72/160 KiB and draw scratch 128 KiB.
- Baseline gameplay peak `0x8d1d0000`. GLdc list capacities 164/72/208 KiB and draw scratch 128 KiB.
- Compact loading peak `0x8d17f000`. GLdc list capacities 212/72/160 KiB and draw scratch 128 KiB.
- Compact gameplay peak `0x8d17f000`. GLdc list capacities 164/72/208 KiB and draw scratch 128 KiB.

## Alley of the Sphinxes, 16 MiB

Recordings `campaign-11-mips120-lean-16` and `campaign-11-mips120-modelrefs-16`.

- Before dictionary preload. Heap break `0x8c6e4000` to `0x8c6e5000`. Live allocations 3,549,464 B to 3,548,016 B (-1,448 B).
- After entity state and dictionary release. Heap break `0x8cbec000` to `0x8cbcd000`. Live allocations 8,729,608 B to 8,599,216 B (-130,392 B).
- After entity precache. Heap break `0x8cf70000` to `0x8cf1b000`. Live allocations 12,409,336 B to 12,068,112 B (-341,224 B).
- Baseline loading peak `0x8cfec000`. GLdc list capacities 32/8/32 KiB and draw scratch 32 KiB.
- Baseline `Last stage: SSDC: loading 'starting session' 100%  (RAM: 576 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- Baseline `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfec000, diff 32768`
- Compact loading peak `0x8cfd2000`. GLdc list capacities 56/8/32 KiB and draw scratch 32 KiB.
- Compact gameplay peak `0x8cfe2000`. GLdc list capacities 64/8/64 KiB and draw scratch 32 KiB.
- Compact `Last stage: SSDC: loading 'starting session' 100%  (RAM: 916 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- Compact `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfe2000, diff 61440`
- Compact `SSDC: OUT OF MEMORY: new of 58 KB (59396 bytes) by 8c0807d2`

## Alley of the Sphinxes, 32 MiB

Recordings `campaign-11-mips120-lean-32` and `campaign-11-mips120-modelrefs-32`.

- Before dictionary preload. Heap break `0x8c6e4000` to `0x8c6e5000`. Live allocations 3,549,464 B to 3,548,016 B (-1,448 B).
- After entity state and dictionary release. Heap break `0x8cbec000` to `0x8cbcd000`. Live allocations 8,729,608 B to 8,599,216 B (-130,392 B).
- After entity precache. Heap break `0x8cf70000` to `0x8cf1b000`. Live allocations 12,409,336 B to 12,068,112 B (-341,224 B).
- Baseline loading peak `0x8d0df000`. GLdc list capacities 268/48/264 KiB and draw scratch 80 KiB.
- Baseline gameplay peak `0x8d0e0000`. GLdc list capacities 328/48/240 KiB and draw scratch 80 KiB.
- Compact loading peak `0x8d08c000`. GLdc list capacities 268/48/264 KiB and draw scratch 80 KiB.
- Compact gameplay peak `0x8d09d000`. GLdc list capacities 388/48/216 KiB and draw scratch 80 KiB.

## Combined build with the WAV read-window change

All these replays use standard entity precache. The 120-polygon
control has the WAV change. The 80-polygon control uses `b7a3192`
with the same media. Its comparison measures both source changes.

| Level | Settings | RAM | Control outcome and loading / gameplay | Combined outcome and loading / gameplay | Peak change | Gameplay frames control / combined |
| --- | --- | ---: | --- | --- | --- | ---: |
| Hatshepsut | 120 polygons | 16 MiB | 60 s completed, -208 KiB / -208 KiB | 60 s completed, -404 KiB / -404 KiB | -196 KiB / -196 KiB | 390 / 626 |
| Hatshepsut | 120 polygons | 32 MiB | 60 s completed, -208 KiB / -208 KiB | 60 s completed, -404 KiB / -404 KiB | -196 KiB / -196 KiB | 390 / 626 |
| Sand Canyon | 120 polygons | 16 MiB | World loaded, failure before gameplay, -4 KiB / — | World loaded, failure before gameplay, -12 KiB / — | -8 KiB / — | — / — |
| Sand Canyon | 120 polygons | 32 MiB | 60 s completed, +340 KiB / +416 KiB | 60 s completed, +160 KiB / +180 KiB | -180 KiB / -236 KiB | 410 / 402 |
| Sand Canyon | 80 polygons, stored NETRICSA | 16 MiB | World loaded, failure before gameplay, -8 KiB / — | 60 s completed, -156 KiB / -68 KiB | -148 KiB / — | — / 418 |
| Sand Canyon | 80 polygons, stored NETRICSA | 32 MiB | 60 s completed, +0 KiB / +64 KiB | 60 s completed, -156 KiB / -68 KiB | -156 KiB / -132 KiB | 416 / 418 |
| Oasis | 80 polygons, stored NETRICSA | 16 MiB | 60 s completed, -236 KiB / -136 KiB | 60 s completed, -496 KiB / -396 KiB | -260 KiB / -260 KiB | 525 / 533 |
| Oasis | 80 polygons, stored NETRICSA | 32 MiB | 60 s completed, -236 KiB / -136 KiB | 60 s completed, -496 KiB / -396 KiB | -260 KiB / -260 KiB | 525 / 533 |
