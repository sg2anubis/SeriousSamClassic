# Dreamcast collision-grid block allocation

The Valley of the Kings diagnostic recorded a 221,184-byte collision-grid
allocation at the loading and gameplay peaks. The original growth path
allocates the replacement while the previous grid array is live and copies
every record. The tested change grows the cell and entry pools in blocks
of 1,024 records. Free slots link through the existing integer next fields,
and the allocation order matches the original pool.

A host test compared 40,000 allocations and frees with the original index
order, including block boundaries, index reuse, live slot contents and resets.
The experiment left replay outcomes unchanged. The biggest observed
gameplay peak reduction was 36 KiB on Sand Canyon in 32 MiB.

Normal difficulty, fast GD-ROM, original archive compression and standard
entity precache. The Dreamcast build uses packed GLdc and a 64 KiB stack.
The `four switches` and `smaller` tests use the corresponding profiles
from the [campaign matrix](flycast-campaign-stock-ram.md).

Heap peaks are relative to `0x8cff0000`. Negative changes are reductions.
The game renders the same timed controller sequence in each observation.

| Level | Profile | RAM | Original outcome and loading / gameplay | Block outcome and loading / gameplay | Peak change | Gameplay frames original / block |
| --- | --- | ---: | --- | --- | --- | ---: |
| Hatshepsut | smaller | 16 MiB | 60 s completed, -208 KiB / -172 KiB | 60 s completed, -220 KiB / -184 KiB | -12 KiB / -12 KiB | 419 / 415 |
| Hatshepsut | smaller | 32 MiB | 60 s completed, -208 KiB / -172 KiB | 60 s completed, -220 KiB / -184 KiB | -12 KiB / -12 KiB | 419 / 415 |
| Sand Canyon | four switches | 16 MiB | World loaded, failure before gameplay, -32 KiB / — | World loaded, failure before gameplay, -36 KiB / — | -4 KiB / — | — / — |
| Sand Canyon | four switches | 32 MiB | 60 s completed, +448 KiB / +684 KiB | 60 s completed, +444 KiB / +680 KiB | -4 KiB / -4 KiB | 420 / 420 |
| Sand Canyon | smaller | 16 MiB | World loaded, failure before gameplay, -4 KiB / — | World loaded, failure before gameplay, -8 KiB / — | -4 KiB / — | — / — |
| Sand Canyon | smaller | 32 MiB | 60 s completed, +340 KiB / +392 KiB | 60 s completed, +336 KiB / +356 KiB | -4 KiB / -36 KiB | 414 / 419 |
| Valley of the Kings | four switches | 32 MiB | 60 s completed, +7,236 KiB / +7,468 KiB | 60 s completed, +7,244 KiB / +7,444 KiB | +8 KiB / -24 KiB | 1151 / 1156 |

## Hatshepsut, smaller, 16 MiB

Recordings `campaign-01-mips120-lean-16` and `campaign-01-mips120-grid-vector-lean-16`.

- Before dictionary preload. Heap break `0x8c8f3000` to `0x8c8f3000`. Live allocations 5,706,472 B to 5,706,752 B (+280 B).
- After entity state and dictionary release. Heap break `0x8ccb0000` to `0x8ccae000`. Live allocations 9,591,648 B to 9,583,640 B (-8,008 B).
- After entity precache. Heap break `0x8ce2b000` to `0x8ce2a000`. Live allocations 11,071,840 B to 11,063,888 B (-7,952 B).
- Original loading peak `0x8cfbc000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Original gameplay peak `0x8cfc5000`. GLdc list capacities 248/8/260 KiB and draw scratch 80 KiB.
- Block pool loading peak `0x8cfb9000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Block pool gameplay peak `0x8cfc2000`. GLdc list capacities 248/8/260 KiB and draw scratch 80 KiB.

## Hatshepsut, smaller, 32 MiB

Recordings `campaign-01-mips120-lean-32` and `campaign-01-mips120-grid-vector-lean-32`.

- Before dictionary preload. Heap break `0x8c8f3000` to `0x8c8f3000`. Live allocations 5,706,472 B to 5,706,752 B (+280 B).
- After entity state and dictionary release. Heap break `0x8ccb0000` to `0x8ccae000`. Live allocations 9,591,648 B to 9,583,640 B (-8,008 B).
- After entity precache. Heap break `0x8ce2b000` to `0x8ce2a000`. Live allocations 11,071,840 B to 11,063,888 B (-7,952 B).
- Original loading peak `0x8cfbc000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Original gameplay peak `0x8cfc5000`. GLdc list capacities 248/8/260 KiB and draw scratch 80 KiB.
- Block pool loading peak `0x8cfb9000`. GLdc list capacities 248/8/208 KiB and draw scratch 80 KiB.
- Block pool gameplay peak `0x8cfc2000`. GLdc list capacities 248/8/260 KiB and draw scratch 80 KiB.

## Sand Canyon, four switches, 16 MiB

Recordings `sand-mips120-16` and `campaign-02-mips120-grid-vector-16`.

- Before dictionary preload. Heap break `0x8ca65000` to `0x8ca65000`. Live allocations 7,221,416 B to 7,221,672 B (+256 B).
- After entity state and dictionary release. Heap break `0x8cdf6000` to `0x8cdc6000`. Live allocations 10,746,976 B to 10,739,680 B (-7,296 B).
- After entity precache. Heap break `0x8cf60000` to `0x8cf5e000`. Live allocations 12,244,936 B to 12,237,696 B (-7,240 B).
- Original loading peak `0x8cfe8000`. GLdc list capacities 96/48/96 KiB and draw scratch 64 KiB.
- Original `Last stage: SSDC: loading 'starting session' 100%  (RAM: 640 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- Original `Out of memory. Requested sbrk_base 0x8cff7000, was 0x8cfe8000, diff 61440`
- Original `SSDC: OUT OF MEMORY: new of 58 KB (59396 bytes) by 8c08115a`
- Block pool loading peak `0x8cfe7000`. GLdc list capacities 96/48/96 KiB and draw scratch 64 KiB.
- Block pool `Last stage: SSDC: loading 'starting session' 100%  (RAM: 648 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- Block pool `Out of memory. Requested sbrk_base 0x8cff6000, was 0x8cfe7000, diff 61440`
- Block pool `SSDC: OUT OF MEMORY: new of 58 KB (59396 bytes) by 8c08130a`

## Sand Canyon, four switches, 32 MiB

Recordings `sand-mips120-32` and `campaign-02-mips120-grid-vector-32`.

- Before dictionary preload. Heap break `0x8ca65000` to `0x8ca65000`. Live allocations 7,221,416 B to 7,221,672 B (+256 B).
- After entity state and dictionary release. Heap break `0x8cdf6000` to `0x8cdc6000`. Live allocations 10,746,976 B to 10,739,680 B (-7,296 B).
- After entity precache. Heap break `0x8cf60000` to `0x8cf5e000`. Live allocations 12,244,936 B to 12,237,696 B (-7,240 B).
- Original loading peak `0x8d060000`. GLdc list capacities 350/48/176 KiB and draw scratch 80 KiB.
- Original gameplay peak `0x8d09b000`. GLdc list capacities 576/48/212 KiB and draw scratch 80 KiB.
- Block pool loading peak `0x8d05f000`. GLdc list capacities 350/48/176 KiB and draw scratch 80 KiB.
- Block pool gameplay peak `0x8d09a000`. GLdc list capacities 576/48/212 KiB and draw scratch 80 KiB.

## Sand Canyon, smaller, 16 MiB

Recordings `campaign-02-mips120-lean-16` and `campaign-02-mips120-grid-vector-lean-16`.

- Before dictionary preload. Heap break `0x8ca26000` to `0x8ca26000`. Live allocations 6,962,216 B to 6,962,312 B (+96 B).
- After entity state and dictionary release. Heap break `0x8cdb4000` to `0x8cd84000`. Live allocations 10,476,768 B to 10,469,304 B (-7,464 B).
- After entity precache. Heap break `0x8ceff000` to `0x8cefe000`. Live allocations 11,963,800 B to 11,956,152 B (-7,648 B).
- Original loading peak `0x8cfef000`. GLdc list capacities 268/8/88 KiB and draw scratch 64 KiB.
- Original `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1028 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- Original `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- Original `GLdc: cannot allocate 8224 B for a polygon block`
- Block pool loading peak `0x8cfee000`. GLdc list capacities 268/8/88 KiB and draw scratch 64 KiB.
- Block pool `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1032 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- Block pool `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfee000, diff 8192`
- Block pool `GLdc: cannot allocate 8224 B for a polygon block`

## Sand Canyon, smaller, 32 MiB

Recordings `campaign-02-mips120-lean-32` and `campaign-02-mips120-grid-vector-lean-32`.

- Before dictionary preload. Heap break `0x8ca26000` to `0x8ca26000`. Live allocations 6,962,216 B to 6,962,312 B (+96 B).
- After entity state and dictionary release. Heap break `0x8cdb4000` to `0x8cd84000`. Live allocations 10,476,768 B to 10,469,304 B (-7,464 B).
- After entity precache. Heap break `0x8ceff000` to `0x8cefe000`. Live allocations 11,963,800 B to 11,956,152 B (-7,648 B).
- Original loading peak `0x8d045000`. GLdc list capacities 378/8/184 KiB and draw scratch 80 KiB.
- Original gameplay peak `0x8d052000`. GLdc list capacities 480/8/152 KiB and draw scratch 80 KiB.
- Block pool loading peak `0x8d044000`. GLdc list capacities 378/8/184 KiB and draw scratch 80 KiB.
- Block pool gameplay peak `0x8d049000`. GLdc list capacities 474/8/158 KiB and draw scratch 80 KiB.

## Valley of the Kings, four switches, 32 MiB

Recordings `campaign-04-mips120-32` and `campaign-04-mips120-grid-vector-32`.

- Before dictionary preload. Heap break `0x8cdcd000` to `0x8cdcd000`. Live allocations 10,794,312 B to 10,794,552 B (+240 B).
- After entity state and dictionary release. Heap break `0x8d3b7000` to `0x8d37b000`. Live allocations 16,714,288 B to 16,707,344 B (-6,944 B).
- After entity precache. Heap break `0x8d5ab000` to `0x8d5aa000`. Live allocations 18,834,128 B to 18,827,088 B (-7,040 B).
- Original loading peak `0x8d701000`. GLdc list capacities 502/48/216 KiB and draw scratch 96 KiB.
- Original gameplay peak `0x8d73b000`. GLdc list capacities 750/48/252 KiB and draw scratch 96 KiB.
- Block pool loading peak `0x8d703000`. GLdc list capacities 502/48/216 KiB and draw scratch 96 KiB.
- Block pool gameplay peak `0x8d735000`. GLdc list capacities 750/48/252 KiB and draw scratch 96 KiB.
