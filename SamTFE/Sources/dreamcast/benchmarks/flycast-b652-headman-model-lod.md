# b652 Headman offline low-detail model trial

The same Headman pose rendered at full detail and at stock Karnak detail shows a geometry loss. The 30-polygon body removes much of the boot, arm and torso silhouette. The 98-polygon trial recovers those shapes. The comparisons below use the same source animation, camera and neutral material. They isolate geometry from texture filtering and in-game lighting. Textured in-game fidelity and hardware appearance remain for owner review.

![Near Headman comparison](headman-lod-near.png)

![Far Headman comparison](headman-lod-far.png)

[Matched WALK animation, 24 source frames](headman-lod-animation.gif)

## Offline bake

Run `prepare_stock_ram_gro.py INPUT.gro OUTPUT.gro --model-lod --meshoptimizer-library PATH`. The flag applies to `Models/Enemies/Headman/Headman.mdl` only. Build the PC library with `-DMESHOPT_BUILD_SHARED_LIBS=ON`. This trial used meshoptimizer revision `a225a5772c29aef9fc8c182791dcaba048817cf9`. No Dreamcast library or default disc option is required. [meshoptimizer source and simplification options](https://github.com/zeux/meshoptimizer/tree/a225a5772c29aef9fc8c182791dcaba048817cf9)

The authored 102-polygon mip has the boot and arm outlines already present. The simplifier used existing texture vertices and positions, locked seams and material borders, and retained 98 polygons. With these locks it could not reach the 80-polygon target. The output uses the single-mip fallback and the original coarsest visibility threshold. The runtime level-wide polygon setting stays at its original value. A host comparison matched all 132 border edges across 12 material groups. [Halo LOD tool notes](https://github.com/JiltedValkyrie/dc-forerunner/blob/d6d6e0cb6cc4525798e8b27429c2687ee8dd4288/tools/lod/README.md)

The bake strips unused vertices from all 257 frames, preserving attachment anchors. All **14,906** retained vertex samples matched the original bytes in the 8-bit input archive. The collision block, frame bounds, anchor transforms, and animation table stayed intact. The combined 16-bit-to-8-bit preparation path was also exercised on the original asset. The candidate archive differed in one entry. Running without `--model-lod` preserved the Headman bytes.

## Stock 16 MiB Flycast

The same b652-derived diagnostic executable loaded both archives. The resident-byte probe sampled `CModelData::GetUsedMemory()` after the model loaded and before lazy first-draw buffers. Headroom uses the peak heap break against 0x8cff0000. The input-16 fight was recreated in each archive, then replayed for 2,400 VBlanks. FPS and frame costs use complete report intervals. Actor trajectories and sampled player placement differed across the two runs, so the raw FPS delta is descriptive. It is insufficient to claim a speed gain.

| Metric | Stock | Baked Headman |
| --- | ---: | ---: |
| Resident model data | 39,799 B | 74,505 B |
| Resident animation vertices per frame | 26 | 58 |
| Retained polygons | 30 | 98 |
| Peak heap-break headroom | 624 KiB | 580 KiB |
| Observed FPS | 16.061 | 17.667 |
| Game ms/frame | 9.103 | 8.512 |
| Draw ms/frame | 40.953 | 35.001 |

The sharper model costs **34,706 resident bytes** above the stock 30-polygon Headman. Both routes completed on stock RAM, with 44 KiB less peak headroom in the candidate. The 805-polygon model is the offline visual reference. The instrumented gameplay runs compared the stock and baked models only.

- Stock CDI SHA-256 `e5ca55bfdf26cc0018fc4e3b396512c54274a0a12eb8f16d3207842b62cce694`
- Candidate CDI SHA-256 `8785318e7f3790e2893df4a6794feb1b6503df8149dd2a1dc47cdb575c180e97`
