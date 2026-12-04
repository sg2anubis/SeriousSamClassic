# b652 Dreamcast compiler flags and Karnak collision O3 trial

## SH-4 ABI

DreamSDK used sh-elf GCC **13.2.0**. The sourced KallistiOS environment printed `KOS_SH4_PRECISION=-m4-single`. CMake's verbose log shows the `kos-c++` wrapper. Replaying the logged `WorldCollision.cpp` invocation with `-###` printed the underlying `cc1plus` command and confirmed **`-m4-single`**. The requested ABI build was conditional on `-m4-single-only`, so both variants used the existing ABI. [GCC SH options](https://gcc.gnu.org/onlinedocs/gcc/SH-Options.html)

## Per-file trial

The baseline is `86d8020` (b652). The trial appended `-O3` to `WorldCollision.cpp`, `WorldCollisionGrid.cpp`, `EntityCollision.cpp`, and generated `MovableEntity.cpp`. The first three were compiled with `-O2` and strict math in the control, while `MovableEntity.cpp` used the engine's `-Os` override. The verbose commands confirmed the last optimization level for each file. The existing floating-point options, including strict math on the first three files, and link-time optimization stayed in both builds. [Halo port compiler comparison method](https://github.com/JiltedValkyrie/dc-forerunner/blob/d6d6e0cb6cc4525798e8b27429c2687ee8dd4288/docs/PERFORMANCE.md)

Both builds started Karnak in stock 16 MiB Flycast, used the same input-16 warm-up and 2,400-VBlank sequence, and applied the same options. The ELF layouts differ, so the warm checkpoint was recreated from the input tape in each binary. The encounters had different player positions and living-entity state at the start of the measured interval. The timing table uses three complete reporting intervals per build and is descriptive of the runs. It cannot establish a compiler speedup.

| Metric | Control | Collision O3 |
| --- | ---: | ---: |
| FPS | 12.137 | 18.115 |
| Game ms/frame | 31.110 | 7.292 |
| Draw ms/frame | 38.917 | 35.846 |
| World clip ms/frame | 19.541 | 2.323 |
| World clip calls in complete intervals | 20,847 | 5,780 |
| ELF text | 3,014,906 B | 3,040,538 B |
| Peak break headroom | 636 KiB | 592 KiB |

The trial added **25,632 bytes of text**. Data and BSS sizes were identical. Both replay arms completed, but the control had a dense 35-frame interval with 17,884 clip calls. The trial's busiest complete interval had 3,464 clips across 154 frames. The workloads differ enough that the replay is insufficient to separate changed fight workload from compiler effects. The experimental CMake edit was reverted so the branch keeps the existing flags.

- Control CDI SHA-256 `e8d3c04ca7adb2aad50c0d5b66e0826419c8f8e8ff31d8054c07f1a7c4fec523`
- O3 CDI SHA-256 `00608da8f0e0e60cd765583b300b035e1131cef7354c7bffdddd8a1515401cba`
