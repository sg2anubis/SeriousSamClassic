# Karnak temple minigun working set and fragmentation

Stock 16 MiB Flycast, Reios, Normal, normal collision, compact projection enabled, and the existing Karnak level settings with weapon-cache pressure. God mode and ammo restocks were route fixtures. This is the allocation-trace build with a 128 KiB trace ring, so compare its exact allocator state within this run. The earlier nontrace reproduction stopped in the same temple area.

At the snapshot near (618.38, 4.00, 1791.02), the rocket launcher was selected. At frame 5742 the heap break was `0x8cfeb000`. The next weapon-cycle input selected the minigun and the guest halted at frame 5758 during loading. The console recorded `new` requesting **52,920 B** and an attempted break of `0x8cff8000`, 32 KiB above the stock allocator ceiling. The 53,248 B break increment includes allocator rounding.

The allocation address is a shared SH-4 linker-folded array routine whose aliases include `CStaticArray<ModelFrameVertex16>::New`. The open operation had allocated a new 384 B model object and its 8,192 B file window. The selected weapon's staged `MiniGun.mdl` has 189 vertices and 35 frames at 8 B per vertex, and the archive's AV17 chunk is exactly 52,920 B. The weapon loader requests that contiguous array before reading the frame chunk or loading the model mips. The trace and archive size attribute this failure to the base view model's frame array. Its later mip and texture requests were unreached in this failure window. Six 4,096 B GLdc upload-scratch allocations also occurred in the input-to-failure window and were freed. This capture cannot tie them to the minigun.

| Staged weapon model | Frame array requested when loaded |
| --- | ---: |
| MiniGun.mdl | 52,920 B |
| Barrels.mdl | 1,328 B |
| Body.mdl | 2,336 B |
| Engine.mdl | 144 B |
| Handle.mdl | 56 B |
| MiniGunItem.mdl | 72 B |
| Shell.mdl | 16 B |

These model-frame sizes come from the exact disc's archive headers. The successful load trace below distinguishes runtime requests from asset sizes.

## Heap immediately before selecting the minigun

There were **134,944 B free inside the committed heap** across 538 chunks, plus **20,480 B** of uncommitted heap growth room below `0x8cff0000`. The largest free chunk held **30,728 B**. The allocator top chunk held 2,112 B, so growing that chunk to the ceiling would provide only 22,592 B. The 52,920 B frame array exceeded either available contiguous option. The sum of free bytes obscured this limit.

| Free chunk interval | Count |
| --- | ---: |
| Below 64 B | 353 |
| 64–255 B | 125 |
| 256–1,023 B | 37 |
| 1,024–4,095 B | 18 |
| 4,096–16,383 B | 4 |
| 16,384–65,536 B | 1 |
| Above 65,536 B | 0 |

The five committed free chunks larger than 4 KiB were 10,248 B, 5,128 B, 4,120 B, 4,104 B and 30,728 B. The following table ranks live payloads lying inside the address spans bounded by consecutive holes above 4 KiB. Some large blocks share a span with other allocations. Their individual release would not necessarily coalesce the entire span.

| Payload | Guest pointer | Owner |
| ---: | --- | --- |
| 139,104 B | `8cf5cbb8` | Colt animation frame array |
| 59,396 B | `8cf0d3b8` | RenderOneModel allocation |
| 41,024 B | `8cfa2b88` | Aligned screen-edge array |
| 32,768 B | `8cf1e680` | GLdc aligned vector |
| 21,844 B | `8cfc9900` | Texture decode buffer |
| 21,844 B | `8cfc4338` | Texture SetAsCurrent buffer |
| 17,590 B | `8cfbfe78` | KOS RAM-disk file buffer |
| 16,452 B | `8ceeace0` | Aligned add-edge array |
| 15,360 B | `8cfb4be0` | Delayed-model array |
| 15,360 B | `8cf52f60` | RenderModel allocation |
| 15,360 B | `8cf35058` | DrawPort text scratch |
| 14,336 B | `8cfb13d8` | Brush render-group scratch |
| 14,336 B | `8cf040b8` | Lens-flare array |
| 11,064 B | `8ceefe50` | Model texture bump directions |
| 10,920 B | `8cf1bbc0` | Texture SetAsCurrent buffer |
| 10,240 B | `8cf947b8` | Renderer AddActiveSector array |
| 8,568 B | `8cf85808` | Model texture bump directions |
| 8,224 B | `8cfb9800` | GLdc polygon block |
| 8,224 B | `8cf80b60` | GLdc polygon block |
| 8,224 B | `8cf7eb20` | GLdc polygon block |

The largest block matched all 139,104 guest bytes against the Colt AV17 chunk. The Colt frame array was live while the rocket launcher was selected. Three of the twenty large blocks were GLdc polygon blocks.

## Successful stock-RAM switch from the spawn checkpoint

A fresh run of the same diagnostic ELF selected the rocket launcher and then successfully equipped the minigun while standing at Karnak's starting position (789.50, 2.00, 2048.00). Unlike the earlier automatic list precache, this capture includes the first weapon-cycle input after the checkpoint, followed by the new 52,920 B frame allocation at VBlank 14768. The weapon was equipped and the guest remained playable after the load.

Across the selection window, requests in model-side code totaled **317,402 B**, with **289,590 B** still live at the end of the window. This includes **56,656 B** of 16-bit frame arrays and **2,092 B** of model mip descriptors, plus geometry and texture-mapping arrays. Texture decode and upload helpers requested **97,380 B** in main RAM across the window. **4,096 B** was still live at the end. File and archive buffers requested 53,582 B and had been freed by then. These are cumulative requests and remaining payload, with repeated scratch allocations included. They are separate from simultaneous peak and VRAM usage. This capture is the successful spawn-area supplemental measurement. The temple run stopped at the first frame allocation.

| Allocation path | Requested bytes | Live at window end | Individual request sizes in bytes |
| --- | ---: | ---: | --- |
| File read windows | 49,152 | 0 | 8,192 � 6 |
| Small file buffer | 2,330 | 0 | 2,330 |
| ISO file handles | 2,100 | 0 | 300 � 7 |
| Model texture bump directions | 62,136 | 62,136 | 11,952, 9,288, 7,680, 7,584, 7,056, 5,520, 5,040, 3,984, 2,016, 1,728, 288 |
| 16-bit frame arrays | 56,656 | 56,656 | 52,920, 2,336, 1,328, 72 |
| Model polygons | 47,376 | 47,376 | 9,204, 6,984, 6,744, 5,284, 4,864, 3,564, 3,224, 2,104, 1,864, 1,144, 1,124, 1,044, 164, 64 |
| Model texture vertices | 44,592 | 44,592 | 7,968, 6,192, 5,120, 5,056, 4,704, 3,680, 3,360, 2,656, 1,936, 1,344, 1,152, 1,088, 192, 144 |
| Model render setup scratch | 36,694 | 8,882 | 3,984, 2,432 � 2, 2,352, 1,328 � 2, 1,280 � 2, 1,168, 996, 800 � 2, 768 � 2, 756, 736 � 2, 588, 584, 384 � 8, 378, 368 � 2, 352 � 2, 336 � 10, 320 � 2, 288 � 4, 256 � 2, 224 � 2, 96 � 4, 48 � 2, 32 � 2, 16 � 2 |
| Model polygon vertices | 28,448 | 28,448 | 5,524, 4,192, 4,048, 3,172, 2,920, 2,140, 1,936, 1,264, 1,120, 688, 676, 628, 100, 40 |
| Model editor-position storage | 21,632 | 21,632 | 2,969, 2,709, 2,268, 2,245, 2,115, 1,747, 1,304, 1,250, 961, 950, 849, 535, 508, 389, 332, 241, 95, 83, 82 |
| Mapping surfaces | 11,816 | 11,816 | 1,684, 1,348 � 3, 1,236 � 2, 788, 564 � 2, 452 � 3, 228, 116 |
| Model mip info | 2,092 | 2,092 | 892, 596, 300, 152 � 2 |
| Model attachment objects | 2,072 | 2,072 | 148 � 14 |
| Model data objects | 1,920 | 1,920 | 384 � 5 |
| Model per-frame metadata | 936 | 936 | 840, 24 � 4 |
| Optional texture objects | 432 | 432 | 24 � 18 |
| Attached model positions | 324 | 324 | 144 � 2, 36 |
| Texture stock objects | 240 | 240 | 120 � 2 |
| Model list nodes | 36 | 36 | 12 � 3 |
| GLdc texture subimage scratch | 36,864 | 4,096 | 4,096 � 9 |
| Decoded mip chains | 32,764 | 0 | 21,844, 10,920 |
| Shrunk texture read scratch | 15,360 | 0 | 12,288, 3,072 |
| GLdc texture upload buffers | 12,288 | 0 | 8,192, 4,096 |
| Texture animation records | 96 | 0 | 48 � 2 |
| Texture animation index arrays | 8 | 0 | 4 � 2 |
