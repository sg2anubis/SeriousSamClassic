# Karnak collision-grid candidate reuse

The default-off `reusegridqueries` switch reuses the last ordered model-collision candidate list for the same grid rectangle. On stock 16 MiB Flycast it cut the grid-query scope by 26% in the warmed replay. Overall frame rate remained essentially flat.

## Cache scope

The slot lives in its own collision grid and holds up to 32 pointers. The key is the exact rectangle from the existing `BoxToGrid` calculation. Adding or removing an entry or clearing the grid invalidates the slot synchronously. The original traversal runs on misses and queries with more than 32 candidates. The cached list contains the pointers in traversal order, after deduplication. Collision masks, narrow-phase tests, touch events and movement still run through the original caller in that order. Field and other non-clip callers use the regular query path.

The slot adds 152 bytes per live SH-4 grid, with no separate heap allocation. The shadow verifier ran the full traversal on every would-be hit and compared candidate counts and pointer order. All **3,776** lists matched, including 2,187 in the first partial report and 1,589 in three complete reports. The actual reuse arm hit **1,279 of 2,848** queries in complete windows (44.9%). No queried list exceeded the slot capacity in this replay.

## Instrumented A/B

Each arm restored the same warmed input-16 Karnak checkpoint, repeated the same 2,400-VBlank input tape and reported the three complete timing windows. The diagnostic build used additional counters and had a separate shadow verification arm. The measured grid phase includes the original and cached paths.

| Timing / sampler | FPS off to on | Game ms/frame | Draw ms/frame | Grid query ms/frame |
| --- | ---: | ---: | ---: | ---: |
| Both on | 17.772 to 17.723 | 6.563 to 6.561 | 37.466 to 37.498 | 0.066 to 0.049 |
| Both off | 18.443 to 18.447 | 6.019 to 5.987 | 34.802 to 34.764 | — |

The busiest complete grid interval dropped from 0.193 to 0.144 ms/frame. The dense first partial interval registered 0.525 to 0.379 ms/frame. The prior heavily loaded zoning study measured a larger grid scope on a different combat trajectory. The measured savings here are scoped to this replay. Heap high-water was 0x8cfbb000 in every instrumented arm, leaving 212 KiB against 0x8cff0000.

The sampler-off arms matched player state at 212 of 212 common samples, living health at 211 of 212, and living poses at 209 of 212. Frame-sampled combat states can diverge as host scheduling changes. The ordered shadow comparison tests candidate equality directly.

Lab CDI SHA-256 `36d352ec6a445ad455e336b2a333eebddd7b26976a9c51792ec8bb5c7fcc9dc9`.

## Clean build

The final build removes the shadow checks and diagnostics. The same cache lookup, hit path and invalidation rules are behind the default-off switch. The validation disc uses `reusegridqueries` in DCOPTS.TXT and checks the loaded switch at the checkpoint before running the final pair with profiling off.

Both clean arms completed with **18.551 FPS** and **34.222 ms/frame draw time**. Game time went from **5.977 to 5.940 ms/frame**. The peak heap break was 0x8cfb5000 in both arms, leaving **236 KiB**. Player state and living health matched at 232 of 232 common samples. Living poses matched at 229 of 232. The switch was confirmed from the disc configuration before checkpoint restore.

Clean CDI SHA-256 `af2a061a97e06cf6a958f3449b3c449d593e05e15dc929b57e88a4e1078f3bbf`. These runs used Flycast's stock 16 MiB configuration.
