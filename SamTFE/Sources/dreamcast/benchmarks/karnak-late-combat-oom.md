# Karnak late-combat allocation failures on stock 16 MiB

These Flycast runs used Normal, stock RAM, the corrected optional small-block pool where indicated, allocation tracing, compact projection, existing Karnak per-level settings, and the normal temple movement and weapon route. The harness used god mode and inventory restocks to reach the same landmarks. Enemy timing and aim varied between runs. All images were emulator-only GDIs. The b666 CDI and its burn hold are unchanged.

## What failed

| Trial | Last observed result |
| --- | --- |
| Existing archive, 16 KiB pool | The 52,920 B minigun frame allocation succeeded. The following 11,952 B request failed in a folded array allocator. The minigun body archive entry and companion 7,968 B and 5,976 B requests identify the failing buffer as 498 bump-direction pairs at 24 B each. |
| Stored combat assets, 4 KiB pool | Stored 98 additional effect, weapon-sound and minigun entries, adding 1,673,715 B of archive payload. All member names, sizes and CRCs matched. The route still failed on a 21,844 B allocation in `CTextureData::Read_t` before the minigun gate. This arm stays unshipped. |
| Sparse bump data, both pools off | Reached the minigun trigger. Its weapon ID was set to 7, but no minigun fire was verified. A 10,920 B allocation failed in `CTextureData::Read_t`. |
| Sparse bump data, 4 KiB pool | Passed the earlier combat failure and reached the minigun trigger. No shot was verified. A 12,288 B strip-buffer request failed in `DCReadShrunkFrame_t`. |
| Sparse bump data, 16 KiB pool | Loaded the minigun, fired 21 rounds, and continued 806 rendered frames past equip. A later 198,144 B request failed. The allocation caller also aliases `CStaticArray<ModelFrameVertex16>::New`; the unique matching AV17 chunk in the archive is the Double Shotgun. Its exact live owner was not independently captured. |

## Lossless model change

The minigun body's largest mip has 498 direction pairs, 488 of which are byte-zero. The old runtime allocated space for all 498 when it found the first nonzero entry. The optional `prepare_stock_ram_gro.py --sparse-model-bumps` stores the nonzero records with sorted vertex indices in Dreamcast-only `TXVS` chunks. Original TXV2 assets continue to load as before. Render preparation retrieves the same directions, and the model writer still emits canonical TXV2. No vertices, normals, texture coordinates or animations were modified.

- Converted 238 mip chunks in 78 models, removing 1,494,564 decoded bytes across the archive. That total is spread across all included assets.
- First world-load checkpoint with the same 104 resident models dropped from 1,175,620 B to 1,141,488 B of reported model data, a reduction of **34,132 B (33.3 KiB)**. Live heap in the corresponding 16 KiB runs dropped 34,824 B.
- The 16 KiB sparse run had 160 KiB of growth room at the 52,920 B request, compared with 48 KiB in the control. Route timing and live assets also affect those figures.
- SH-4 build and archive CRC checks passed. The converter reconstructed every modified TXV2 chunk byte for byte during preparation. The production CLI and the test archive were compared by individual entry name, uncompressed length, and CRC.

The original minigun model-array failure passed with the 16 KiB pool. Release readiness is still open on stock RAM. The later texture workspace and contiguous weapon-frame requests need their own fixes. Keep the pool and sparse asset format opt-in.
