# Karnak reusable ZIP window trial on stock 16 MiB

**The single-window cache reduced allocation churn and produced no consistent fragmentation benefit.** Both warm routes reached Karnak gameplay and ran out of memory during the weapon sweep. Both cold routes completed the sweep. The tested prototype is retained in commit [c23949c](https://github.com/sg2anubis/SeriousSamClassic/commit/c23949c5160e28ec10d99836f2af76437a46dfc7). The memory branch tip drops the experimental allocator.

## Trial and controls

The bundled inflater allocates a 32 KiB DEFLATE history window for each compressed GRO member it opens. The experimental default-off `reusezipwindow` switch retains one window per process. It zeroes the reused window to match `calloc`, and a second simultaneous stream still gets its own allocation. Access is serialized by the existing ZIP lock. The cache can hold 32 KiB even with no compressed member open. Stored archive members and the inflater's other allocations follow their existing paths.

One repacked b652plus CDI and one ELF served all four runs. The harness set the trial switch only at the first main menu, after the common boot path. `trimmenumemory` was enabled in every run. Flycast used stock 16 MiB RAM and Fast GD-ROM. Normal difficulty was selected through the menus. The warm route played Hatshepsut briefly, used Stop Game, and selected Karnak through Custom Level. The cold route used Custom Level directly from the boot menu. After the opening message closed, the controller used the same weapon-sweep and movement input sequence with the usual god and giveall cheats.

I sampled dlmalloc's top chunk and regular and fast bins approximately four times per second. Existing free-block sizes include allocator overhead and exclude uncommitted heap growth. The vblank trace checked the heap-break peak separately against the stock ceiling at `0x8cff0000`. Identical controller input can meet different game frames, particularly during disc waits.

## Results

| Stock 16 MiB metric | Warm off | Warm on | Cold off | Cold on |
| --- | ---: | ---: | ---: | ---: |
| Median largest free block while loading Karnak | 102,400 B | 69,632 B | 32,776 B | 23,160 B |
| Median largest free block at initial Karnak gameplay | 59,696 B | 52,256 B | 111,392 B | 114,880 B |
| Median live heap at initial Karnak gameplay | 11,943,984 B | 11,976,456 B | 11,717,296 B | 11,750,216 B |
| Minimum break headroom through the sweep or failure | 60 KiB | 8 KiB | 284 KiB | 276 KiB |
| Weapon sweep and movement | OOM during sweep | OOM during sweep | Completed | Completed |

The warm enabled run reused the window **3,808 times** and used **28 independent windows** when streams overlapped. The cold enabled run logged **2,962 reuses** and **16 overlap allocations**. These totals include activity since the trial was enabled at the main menu. The measured live-heap increase at initial gameplay was roughly the size of the cached window in both routes.

At the warm failure, the control had **1,005,664 bytes** free inside the heap with a largest block of **77,120 bytes**. The enabled run had **764,440 bytes** free with a largest block of **78,392 bytes**. Their allocation requests were **134,568 bytes** and **198,144 bytes**, respectively. Both had already completed the first uncached grenade-launcher switch. The immediate weapon states and requested sizes differed, so the failure-size difference cannot be assigned to the cache. The runs halted about 29 seconds after the stable gameplay marker. Submitted controller events after the halt were excluded from completion.

The allocator test passed independent overlapping windows, zeroing on reuse and ordinary non-window allocations. A second host test used the game's bundled inflater to interleave two raw DEFLATE streams and then decode again using the returned window. All output matched the original bytes. There was no physical-console run or overnight campaign.

- ELF SHA-256 `e78cbf86aa7a308cf2fe585036c2264630e2fedd6deba8dfdaa43a0ef81daaf9`
- CDI SHA-256 `83cf9e0e7c0e5e0d8a8bf1ce8636032dac194aebf70e60bc724e8b6e2672507e`
- `1_00c.gro` SHA-256 `e87b551641a5f18bc8e65a7e42209715f2ce18d014f58eee3bb15421a5a1c9e2`
