# Structural memory changes at the 80-polygon model limit

These Flycast replays use the stock campaign worlds, an 80-polygon model
mip threshold, the 64 KiB game thread stack, the stored Fire02 texture,
and standard entity precache. Each gameplay window lasts 60 seconds.
The heap-break figures include the allocator's free space and are relative
to the stock RAM ceiling. Live heap counts are taken after entity precache.
Expanded RAM was used to measure a complete window after each target failed
in stock RAM.

## Brush plane mapping vectors

The Dreamcast working plane retains the normalized relative U axis and
reconstructs the mapping origin and V axis from the resident plane. This
reduces each working plane from 68 to 44 bytes. A host comparison of 3,024
normal and distance combinations produced byte-for-byte identical vectors.

| Level | Stock RAM, control and trial | Expanded live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Both failed during loading | 163,912 B | +4,796 → +4,636 KiB | +4,796 → +4,636 KiB |
| Karnak | Both failed while creating entities | 137,528 B | +8,360 → +8,224 KiB | +8,544 → +8,408 KiB |
| Luxor | Both failed during loading | 127,696 B | +4,192 → +4,064 KiB | +4,652 → +4,512 KiB |

The expanded runs completed the gameplay window in all three levels.
Replay identifiers use the prefix `campaign-NN-` and the profiles
`mips80-structural-control` and `mips80-plane-relative-axis`.

## Texture state records

Dreamcast texture state records shrink from 20 to 8 bytes. The stored
types cover every filter, anisotropy and wrap value used by GLdc. The
compiler checks the new size. This comparison adds the texture state
change to the brush plane change above.

| Level | Stock RAM | Additional live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Failed during loading | 91,784 B | +4,636 → +4,544 KiB | +4,636 → +4,544 KiB |
| Karnak | Failed while creating entities | 90,312 B | +8,224 → +8,136 KiB | +8,408 → +8,320 KiB |
| Luxor | Failed during loading | 77,896 B | +4,064 → +3,988 KiB | +4,512 → +4,448 KiB |

All three expanded runs completed 60 seconds. The new replay profile is
`mips80-plane-axis-texparams`.

## Model patch descriptors

A stock asset scan found 34 of 355 models with the current patch format
contained any nondefault patch metadata. Dreamcast models now allocate the
32 patch descriptors when they first encounter meaningful metadata.
The loader takes the same approach for legacy assets and retains the on-disc
format when writing either populated or empty descriptors.

| Level | Stock RAM | Additional live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Failed during entity loading | 217,176 B | +4,544 → +4,332 KiB | +4,544 → +4,332 KiB |
| Karnak | Failed while creating entities | 288,632 B | +8,136 → +7,848 KiB | +8,320 → +8,040 KiB |
| Luxor | Failed during entity precache | 274,688 B | +3,988 → +3,720 KiB | +4,448 → +4,180 KiB |

The expanded runs with `mips80-structural-model-patches` completed 60 seconds
in all three levels. The cumulative live heap savings were 472,872 B in
Valley of the Kings, 516,472 B in Karnak and 480,280 B in Luxor.

One stock 16 MiB diagnostic added `nomodelpreload` and deferred entity precache
to the cumulative build. Valley of the Kings hit a 204 KiB heap extension
during the later part of loading. Karnak hit an 8 KiB heap extension during
entity loading. These requests measure allocator growth at the point of failure.
The remaining peaks in the table show the total gap for the standard policy.

## Stock RAM regression checks after the three changes

Each previously passing level ran once in 16 MiB. Each reached the end of
the first 60-second gameplay window. Alley of the Sphinxes used deferred
precache and `nomodelpreload`. The other levels used the standard policy.
The values show headroom to the nominal RAM limit. KallistiOS also
reserves 64 KiB for the kernel stack at the top of RAM.

| Level | Loading headroom | Gameplay headroom |
| --- | ---: | ---: |
| Hatshepsut | 1,736 KiB | 1,700 KiB |
| Sand Canyon | 1,132 KiB | 1,100 KiB |
| Moon Mountains | 2,768 KiB | 2,768 KiB |
| Oasis | 1,416 KiB | 1,316 KiB |
| Dunes | 3,388 KiB | 3,324 KiB |
| Suburbs | 3,676 KiB | 3,676 KiB |
| Sewers | 4,280 KiB | 4,280 KiB |
| Alley of the Sphinxes | 932 KiB | 760 KiB |

The disc uses `smallglimmediate`, `uploadonlyshadows`, `compactrainmaps`,
`compactnetricsa`, `lowrammodelmips=80`, `smallgllists`, `lazyeffectframes`,
`streamaica`, `streamtexframes` and `shareglblocks`.

## Shared BSP leaves

Each loaded Dreamcast BSP tree stores its split nodes and shares two leaf
objects for the inside and outside classifications. A 32-bit host check
loaded, wrote and reloaded 6,478 BSP chunks from the supplied worlds.
Every branch plane, branch tag and leaf classification matched.

| Level | Additional live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 362,688 B | +4,332 → +3,984 KiB | +4,332 → +3,984 KiB |
| Karnak | 260,456 B | +7,848 → +7,608 KiB | +8,040 → +7,800 KiB |
| Luxor | 113,768 B | +3,720 → +3,612 KiB | +4,180 → +4,076 KiB |

All three `mips80-bsp-shared-leaves` replays failed while loading under
stock RAM and completed the gameplay window under expanded RAM.
