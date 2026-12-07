# Brush mip rejection A/B/A on stock 16 MiB

Claude's `334ba10` trial rejects a static non-zoning brush before its sectors enter the active list when the first-mip box misses the movement path. `clipsectorbox` stayed enabled in every arm. Only `clipbrushbox` was changed from off to on to off. Each arm restored the same checkpoint from that test's ELF, with the same clock, settings, and camera. The original saves were made on an older executable, so these checkpoints recreate the native encounters using the same level assets. All measurements use stock 16 MiB, normal difficulty, fast disc reads, and single-threaded rendering in Flycast. The profiler adds timing overhead. Treat these as comparisons under the probes.

## The Great Pyramid

The primary comparison used the recreated nine-Kleer floor checkpoint at (-0.44, 0.01, -223.00), the same checkpoint used for the [touch and ray attribution](pyramid-kleer-touch-ray-attribution.md). The event and ray probes were disabled throughout the A/B/A. This diagnostic ELF includes Claude's patch ported onto the action-tape executable. ELF SHA-256 `c157983367e58436d388bdc02a38d8d48df031e65bb203d21d38e0037f72e7c4`.

| Arm | Frame count | Elapsed emulated s | FPS | Game speed | Brush ms/frame | Sectors/clip | Sector-box rejections/clip |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| A, off | 97 | 73.317 | 1.323 | 32.8% | 168.20 | 37.62 | 24.09 |
| B, on | 97 | 71.033 | 1.366 | 33.9% | 143.51 | 13.55 | 0 |
| A, off | 97 | 73.333 | 1.323 | 32.8% | 168.13 | 37.62 | 24.09 |

Six complete phase reports per arm, covering 79/81/79 frames, give the brush means and counts. The first mixed pre-checkpoint report was discarded. Full-arm FPS is from the frame and VBlank boundaries. The tape recorded and matched **480 of 480 `ChecksumForSync(2)` values** in both replay arms, with zero tape errors and identical final sampled position and health. The frame callback observed an extra completed simulation tick outside the 480 checks in each arm. Relative to the mean of both controls, the switch saved **24.65 ms/frame (14.7%)** in the brush phase and improved whole-arm FPS by **3.2%**. The switch prevents the rejected brushes' sectors from reaching the sector rejection counter.

A second native checkpoint started with ten Kleers. The earlier trial ELF SHA-256 was `2a91cd2c6d73f28e843df19b01831679fccfc3b97f8c1512e13578d95e41a9ca`. FPS was **1.360 → 1.404 → 1.360** and game speed **33.7% → 34.8% → 33.7%**. The brush phase was **180.30 → 150.81 → 180.31 ms/frame** over complete logged windows. The switch-on phase sample includes 65 frames versus 75 in the two controls, so the 29.5 ms difference has a slightly less closely matched timing window than the nine-Kleer result. Both comparison arms matched all 480 control checksums.

## Metropolis bend

Native recreation is in progress. The trial has passed the first gated stretch and saved a route checkpoint. This section will record FPS, speed, brush timing and 480-tick parity once the bend arms complete. The Pyramid result does not validate Metropolis or retail. Both switches retain their existing defaults.
