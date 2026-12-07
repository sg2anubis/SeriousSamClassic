# Fast marker scans on stock 16 MiB Flycast

The test applies Claude's [`22f897b` marker change](https://github.com/sg2anubis/SeriousSamClassic/commit/22f897b) to the existing isolated action-tape build. `fastmarkerscan` uses an exact class pointer and finds the source and destination markers in one traversal, preserving iteration order and the original strict less-than comparison. Both `clipsectorbox` and `clipbrushbox` stayed on. Only `fastmarkerscan` changed between arms. The current shared code base remains `826bcf6`. The trial preserves the local renderer/assets and diagnostic harness to make the before/after replay comparable.

The ELF at local commit `eb18d34` has SHA-256 `fa90e0af25b6568864cbb2ee176f665d2c34c73f5fabae8e0d5ec2ba04375482`. Each landscape uses a freshly recreated native checkpoint because the old emulator saves embed their guest executable. Each arm restored the same fresh checkpoint on 16 MiB Flycast. It recorded or replayed 480 simulation actions and compared `ChecksumForSync(2)` per tick. Reported game speed and FPS are emulated measurements with phase and detail probes on.

## Pyramid nine-Kleer opening

The capture was at (0.36, 0.00, -223.00) with nine active Kleers. The live count grew during the fight. No new movement or fire input was given during the timed run. The window is the same native checkpoint as the [last visibility cast probe](pyramid-visibility-last-cast.md).

| Arm | FPS | Game speed | Kleer touch ms/frame | Marker scan ms/frame inside touches | Marker scans inside touches |
| --- | ---: | ---: | ---: | ---: | ---: |
| Off | 1.367 | 33.889% | 114.034 | 59.122 | 21,738 |
| On | 1.455 | 36.066% | 70.153 | 15.408 | 10,869 |
| Off again | 1.367 | 33.889% | 114.000 | 59.087 | 21,738 |

All three rendered 97 frames and dispatched 26,498 Kleer touches during the measured arms. The two replay sequences matched **480 of 480** control checksums with zero tape errors. Final observed player placement and health matched. The host frame boundary observed one additional simulation tick outside the checked range in every arm.

The change saved **43.70 ms/frame in marker scans (74.0%)** and **43.86 ms/frame in the inclusive touch handlers**. The one-pass path halved the number of scans. FPS and simulation speed rose by about **6.4%**. The optimized arm retained the same visibility-ray counts and results during the 360-tick repeat probe, including 3,805 immediately preceding repeats.

## Metropolis bend

The same stock-RAM A/B/A is in progress. The isolated native route is advancing through the level to recreate the bend checkpoint, after recovering onto the stairs from the opening pit. No Metropolis timing result is included yet.
