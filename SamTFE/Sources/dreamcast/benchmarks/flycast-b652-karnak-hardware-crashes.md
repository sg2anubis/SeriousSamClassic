# b652 Karnak hardware crash follow-up

The owner's b652plus CDI and matching ELF identify source revision `86d8020`. I ran the disc on stock 16 MiB Flycast with Fast GD-ROM enabled. The warm route was New Game on Normal, Hatshepsut gameplay, **Stop Game** back to the main menu, then Custom Level, Karnak on Normal. The cold control went straight to Karnak via Custom Level. The controller selected the actual menu items, and the game reported the loaded world paths. The overnight campaign stayed paused.

## Warm load

The exact hardware disc reproduced a warm-entry OOM. The console stopped at 75% of entity loading on a 1,888-byte request. Flycast got through the entity state and failed while starting the player's first render on a 7,632-byte allocation. At that point `sbrk` was `0x8cfef000` with **4,096 bytes** left to the `0x8cff0000` ceiling. The allocator held **1,264,040 free bytes**, with a **6,536-byte largest chunk** and only 704 bytes in the top chunk. The failure was a contiguous-allocation problem amplified by retained heap use. The cold control loaded and played.

| Exact disc sample | Live heap | Free inside heap | Largest existing free chunk |
| --- | ---: | ---: | ---: |
| Boot main menu | 1,200,448 B | 263,264 B | 90,568 B |
| Hatshepsut gameplay | 7,674,112 B | 97,440 B | 49,560 B |
| Main menu after Stop Game | 2,175,648 B | 5,595,904 B | 1,845,960 B |
| Warm Karnak failure | 11,865,080 B | 1,264,040 B | 6,536 B |

I read the allocator's top chunk and regular/fast bins from guest memory. The size of a free chunk includes allocator overhead. Live and free at milestones inside headless loading use the game's `mallinfo` probe.

| Karnak load milestone | Cold live / free inside heap | Warm live / free inside heap |
| --- | ---: | ---: |
| Before dictionary preload | 6,235,224 / 147,784 B | 7,760,240 / 150,576 B |
| After texture-only preload | 6,349,496 / 279,272 B | 7,865,840 / 257,968 B |
| Entities 75%, margin to stock ceiling | 2,168 KiB | 612 KiB |
| After entity state and dictionary release | 10,756,128 / 689,536 B | 11,833,352 / 1,140,120 B |

The model stock was back at its boot count after Stop Game (3 live out of 3). The extra referenced assets were NETRICSA, crosshair and simple-shadow textures, plus the player's ready quote. The renderer trim accounts for most of the increase. I left the remaining roughly 0.2 MiB unassigned.

## Menu trim A/B

The default-off `trimmenumemory` switch releases GLdc frame scratch and the engine renderer's world scratch after the single-player world is cleared. These are the same release routines used at campaign level changes. They rebuild on demand. The switch preserves the menu, weapon, world, and VMU logic.

The A/B used one rebuilt ELF and a CDI repacked from the original disc's extracted files. Both arms had the same assets and the same controller tape. Only the trim switch differed. I also ran the original CDI as described above, since the repacked CDI has a different link layout.

| Metric | Trim off | Trim on |
| --- | ---: | ---: |
| Live heap at the post-Stop difficulty menu | 2,178,120 B | 1,438,384 B |
| Free heap at the post-Stop difficulty menu | 5,595,800 B | 6,335,536 B |
| Largest free chunk at that menu | 1,896,048 B | 1,896,048 B |
| Lowest margin to `0x8cff0000` | 12 KiB at OOM | 208 KiB |
| Karnak outcome | OOM before gameplay | Reached gameplay and continued running |

The trim call directly released **756,112 bytes**. The comparison at the later menu shows **739,736 fewer live bytes**, after the menu rebuilt its own buffers. The off arm requested a break at `0x8cff2000` from `0x8cfed000`. The on arm reached the Karnak play window, including closing the opening message. Physical confirmation is pending.

## Grenade launcher crash

The same retail CDI loaded the cold, uncached grenade-launcher model and attachments, logged a **182,544-byte** weapon-stock release, then completed a 19-input weapon sweep and four movement holds. Karnak did not reproduce the reported bad read. `please god` and `please giveall` gave access to all weapons for the test.

The exact retail ELF shows the engine running in the separate `DCGameThread` created with a **48 KiB allocated stack**. Its measured range was `0x8c3965c8..0x8c3a25c8`. The KOS bootstrap thread uses the top-of-RAM reservation and waits in `thd_join`. The measured game stack therefore does not border the high heap break. The existing paint recorded **24,152 bytes** at boot and **24,880 bytes** after the first game frames, including the launcher and sweep. **24,272 bytes** of paint survived. Sampling captured that deepest region during an IRQ cleanup; it did not provide a full backtrace at the deepest instruction.

The retail ELF prologues reserve 156 bytes including saves for `CPlayer::ActiveActions` and 3,296 bytes including saves for `CModelData::Read_t`. The weapon request dispatch passes a fixed-size `ESelectWeapon` event. The bad read after `ActiveActions` is consistent with a clobbered saved register, but neither the stack measurements nor the replay establishes the source of the corruption. There is no stack-reserve change. A targeted protected build of the gameplay units is a follow-up for the physical repro, where the bad read was observed.
