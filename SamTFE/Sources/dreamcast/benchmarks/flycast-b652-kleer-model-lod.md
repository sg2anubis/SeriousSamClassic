# b652 Kleer offline mesh trial

`prepare_stock_ram_gro.py INPUT.gro OUTPUT.gro --model-lod --model-lod-enemy kleer --meshoptimizer-library PATH` selects only `Models/Enemies/Boneman/Boneman.mdl`. Without an enemy selector, the existing Headman recipe still applies. Both bakes are opt-in disc-preparation steps.

The Kleer's full mesh has 893 polygons, and its stock low Dreamcast mip has 44. Meshoptimizer simplified the authored 123-polygon mip to **109 polygons** with texture seams and part borders locked. It could not reach the requested 80 polygons under those locks. The baked single mip keeps the stock visibility threshold. All 149 border edges across 20 material groups matched. The bake preserved collision data, animation tables, attachment anchors, and all **10,080** remaining vertex samples across **126 frames**. An archive test verified that only the selected Kleer entry changes, and that the default and Headman selections retain their original behavior. This test used the same PC meshoptimizer library as the Headman trial.

## Matched 16 MiB Flycast frames

Both pairs were captured from the same paused Dunes Kleer (entity 138). The capture executable swapped the model data during the game's normal draw and kept the same texture, camera, lighting, actor, and animation interpolation (source frames 0 and 77, blend 0.353470). The HUD and pause text were hidden for both. I used the diagnostic camera near a spawn area. It exposes green clear color in the backdrop, visible in the full frames. Each stock repeat matched its first capture across all 307,200 pixels. The close pair differed in 6,605 pixels, and the far pair differed in 1,766 pixels. Both difference boxes were confined to the Kleer.

![Close in-game comparison](kleer-near-comparison.png)

![Far in-game comparison](kleer-far-comparison.png)

[Uncropped close frames](kleer-full-frames.png)

## RAM

| Stock 16 MiB test | Stock model | Baked model | Increase |
| --- | ---: | ---: | ---: |
| Dunes, before lazy draw buffers | 31,002 B | 52,432 B | **21,430 B** |
| Karnak, before lazy draw buffers | 29,102 B | 52,432 B | **23,330 B** |

The probe uses `CModelData::GetUsedMemory()` with the disc's 8-bit frame data. The Dunes capture reached gameplay and rendered both meshes with 6,828 KiB of minimum unused heap-break space against `0x8cff0000`. That diagnostic keeps both models resident, so its peak is not the cost of replacing one mesh with the other. The Karnak camera approach hit a separate 25,600-byte allocation failure with both copies resident. A whole-level run with the replacement alone, frame-rate effects, and physical-console appearance remain unverified.
