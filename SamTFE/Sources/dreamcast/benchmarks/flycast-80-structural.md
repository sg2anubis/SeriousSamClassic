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
planes from the campaign data produced byte-for-byte identical vectors.

| Level | Stock RAM, control and trial | Expanded live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Both failed during loading | 163,912 B | +4,796 → +4,636 KiB | +4,796 → +4,636 KiB |
| Karnak | Both failed while creating entities | 137,528 B | +8,360 → +8,224 KiB | +8,544 → +8,408 KiB |
| Luxor | Both failed during loading | 127,696 B | +4,192 → +4,064 KiB | +4,652 → +4,512 KiB |

The expanded runs completed the gameplay window in all three levels.
Replay identifiers use the prefix `campaign-NN-` and the profiles
`mips80-structural-control` and `mips80-plane-relative-axis`.
