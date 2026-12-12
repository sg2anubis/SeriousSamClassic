# Karnak allocator recheck on stock 16 MiB

## Cold loading without allocation tracing

All four arms used the same `a4265fc` build with allocation tracing compiled out. They booted cold in 16 MiB Flycast. Times use nominal 60 Hz guest VBlanks from selecting Karnak. Identical controller fire input skipped the opening camera in all four arms.

| Switches | World ready | First gameplay |
| --- | ---: | ---: |
| Both off | 169.883 s | 179.367 s |
| Small-block pool only | 169.833 s | 179.300 s |
| Shared filenames only | 169.850 s | 179.333 s |
| Both on | 169.850 s | 179.333 s |

The earlier +7.58 s to first gameplay did not reproduce. In the earlier trace, the world-ready difference was only +0.217 s. Most of the difference accrued between the world-ready and first-gameplay markers. That earlier trace used different camera skip timing, so the data cannot isolate a tracing effect from the camera interval.

## Pool v2 with shared filenames on

These runs used `c6e1d84` with allocation tracing on, the stock ceiling at `0x8cff0000` and a warm sequence of Karnak → Stop Game → Karnak → Stop Game → Hatshepsut. “Largest free block” is the largest committed chunk inside the general heap. It excludes growth above the current break and free slots reserved to the pool.

| Chunk size | Cold world ready / gameplay | First Stop pool / largest block | Second Stop pool / largest block | Final warm Hatshepsut |
| --- | ---: | ---: | ---: | --- |
| 4 KiB | 169.867 / 179.350 s | 66 chunks, 264 KiB / 120,960 B | 194 chunks, 776 KiB / 1,052,664 B | Stalled during startup in KOS malloc, after Karnak reloaded successfully |
| 16 KiB | 169.967 / 186.800 s | 56 chunks, 896 KiB / 942,072 B | 66 chunks, 1,056 KiB / 770,040 B | Reached gameplay |
| 64 KiB, earlier v1 trace | 169.967 / 186.800 s | 20 chunks, 1,280 KiB / 716,808 B | 21 chunks, 1,344 KiB / 552,976 B | Reached gameplay |

The 16 KiB arm reserved 384 and 288 KiB less at the two stops than the earlier 64 KiB arm. The 4 KiB figures came from a run that later stalled. Use them as diagnostics pending a corrected replay.

### Temple minigun

- **16 KiB:** At the 52,920 B allocation gate (VBlank 32939), the heap held 332,456 B free with a 57,800 B largest block and 110,592 B growth room. There were 88 chunks, 40,352 B of spare slots, and no pool fallbacks to the general heap. Trace entry 32940 confirms the allocation succeeded. The game then exhausted the heap while loading `Models/Weapons/MiniGun/Body.mdl`. The allocator requested 24,576 B of growth from `0x8cfec000` to `0x8cff2000`, 8 KiB beyond the ceiling. At the stable failure snapshot, committed free space was 137,824 B, the largest committed block was 4,480 B, and growth room was 16,384 B.
- **4 KiB:** Two cold boots reached gameplay and stalled before the minigun allocation gate. The main thread repeated PC `0x8c1f86d0` in the KOS `mallinfo` free-bin traversal. Both runs had a reachable node at `0x8c583240` with size word `0x40b08000` and a backward link of `0x00000034`, outside guest RAM. The first stall occurred early in weapon cycling with frame 606 fixed. The second did the same with frame 604 fixed. The separate warm Hatshepsut stall sampled different KOS malloc instructions, so the same writer is unconfirmed there.

### Why chunk index 256 breaks

`PoolPage::chunk` has 13 bits and the pool allows 1,024 chunks. In `TakePage`, `pg->chunk = (uint8_t)iBest` narrows the index to 8 bits before storing it. Chunk 256 is therefore recorded as chunk 0. `ReturnPage` uses this wrong index to update the chunk table and may return a different chunk to KOS while it is still live. The 4 KiB warm run peaked at 339 allocated chunks. A local candidate removes the narrowing cast (`pg->chunk = iBest;`). The regression allocates 257 one-page chunks, checks the final page's index, and drains the pool while checking chunk frees. The corrected allocator built into the full SH-4 executable. The host regression now reproduces the bad index on the original source and passes with the one-line correction. The randomized allocator tests also passed with 4, 16 and 64 KiB chunks after making the allocation-failure injection deterministic. Keep the pool opt-in and the b666 burn hold in place.


## Corrected 4 KiB replay

The two corrected stock 16 MiB runs used the same v2 disc data and switches as the failed 4 KiB tests. The isolated source commits are `f61648a` (index fix) and `423bc9e` (host regression). The review patch is in the Codex workspace.

- **Warm sequence passed:** Karnak → Stop Game → Karnak → Stop Game → Hatshepsut. Karnak reached gameplay at VBlank 24513 after the first Stop Game. Hatshepsut reached gameplay at VBlank 31910 and confirmed its leg at 32330. The pool peaked at 352 chunks and had zero unassigned pages in stable samples. The old build stalled before Hatshepsut gameplay.
- **Cold combat passed the corruption point:** the fixed run continued from frame 606 to frame 3345, with a peak of 353 chunks. The later stop was an explicit system-memory failure before the minigun gate. At VBlank 29698 a 32 KiB heap growth would have taken the break from `0x8cfe9000` to `0x8cff1000`, 4 KiB over the ceiling. The closest sample had 451,648 B free in the committed heap, a 38,456 B largest free block, and 28,672 B growth room. The trace did not identify the failed caller. This replay verifies the index bug fix and leaves combat memory capacity open.
