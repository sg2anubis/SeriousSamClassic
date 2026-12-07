# Combined brush rejection with replay probes off

Stock 16 MiB Flycast, same executable and checkpoint for all three arms on each map. Both `clipsectorbox` and `clipbrushbox` were off in A, on in B, and off again in A. Each run restored the saved encounter and applied neutral controller input for exactly 480 session ticks. The saved checksums from the earlier trial and the per-phase timings were disabled. This run reports FPS and simulation speed only.

The sampler had already been created at boot in the original saves. Its runtime option alone does not stop that existing thread. The harness verified the exact linked code and directed the sampler to return normally after its next sleep. It did this in **every** restored arm. The new logs have no periodic samples or phase-probe lines during measurements. The replay executables still contain legacy engine profiling code compiled with `DC_PROFILE=ON`, and the disc and game logic were identical across arms. These are emulator results with the extra replay probes disabled. Absolute timing for a release build or retail hardware is still open.

| Scene | Both switches | FPS | Game speed |
| --- | --- | ---: | ---: |
| Metropolis bend | Off | 1.904 | 48.11% |
| Metropolis bend | On | 4.315 | 89.27% |
| Metropolis bend | Off again | 1.904 | 48.11% |
| Pyramid nine-Kleer opening | Off | 1.920 | 45.17% |
| Pyramid nine-Kleer opening | On | 2.743 | 60.40% |
| Pyramid nine-Kleer opening | Off again | 1.919 | 45.16% |

Metropolis uses the recreated bend checkpoint and ELF SHA-256 `2a91cd2c6d73f28e843df19b01831679fccfc3b97f8c1512e13578d95e41a9ca`. Its control used 95 frames in 2,993 VBlanks, versus 116 frames in 1,613 VBlanks with both switches on. Pyramid uses the recreated nine-Kleer checkpoint shared with its event/ray trace and ELF SHA-256 `c157983367e58436d388bdc02a38d8d48df031e65bb203d21d38e0037f72e7c4`. Its controls used 102 frames in 3,188 and 3,189 VBlanks and the switch-on arm used 109 frames in 2,384 VBlanks.

The final sampled player position and health matched across arms in both scenes. The earlier [brush-box trial](clipbrushbox-stock-ram-aba.md) covers checksums with `clipsectorbox` enabled in every arm. No tick checksums were collected here. The current merged base is `826bcf6`, which carries both switches default-off. The local replay builds were left pinned to their earlier checkpoints for the comparison.
