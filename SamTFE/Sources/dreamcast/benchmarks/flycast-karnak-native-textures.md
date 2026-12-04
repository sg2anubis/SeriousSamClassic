# Karnak PowerVR texture trial on stock RAM

Tested a separate 16 MiB Flycast disc against the existing campaign recipe. Both runs entered Karnak through New Game on Normal with `flatshadows weaponcachepressure`, Fast GD-ROM and the built-in `profile` sampler. They used the same release executable, based on the memory branch at `e368aaa` with the native texture loader applied. The prepared disc substituted the experimental `1_00c.gro`. Brush strips were off for both runs.

| Artifact | SHA-256 |
| --- | --- |
| Matching ELF | `b574339dc4a520dbc9976d5a8ad8e26330811eeb704f627c521372ee24f7e091` |
| Control CDI | `922ce0e531d749d8d214e4669ed118f0f93f4e028c86a29eda1620791eb52797` |
| Prepared CDI | `81a2bd67f3715dcf217cae224faa1ed36c9c3307e5fbb30bc207514ea7780586` |
| Prepared base GRO | `c15d4b7a9c29ad694dd7e3d889476ed22f1971dbcad87ac9539c07ce9956b6d8` |

## Conversion

The starting point was section 2 of [the rendering and textures notes](https://github.com/sg2anubis/SeriousSamClassic/blob/9b94a2b/SamTFE/Sources/dreamcast/notes/rendering-and-textures.md). The trial selects the 20 largest opaque single-frame v4 brush texture references from Karnak whose source dimensions are at least 128×128. It also selects the two eligible small textures, `White.tex` and `Wall00.tex`, as PAL8.

The stock Dreamcast texture cap is 4,096 texels per ordinary world texture. The converter uses the same box reduction to that cap as the runtime loader, applies the stock `-2` sharpen kernel offline, and encodes with KOS `pvrtex` 1.0.2. The texture uploads retain the stock dimensions, including rectangular shapes. The PowerVR bridge currently uses base levels and plain texture filters, so the trial encodes base-only VQ and PAL8. Every VQ texture uses a full 2 KiB codebook. Each of the two PAL8 textures has its own hardware palette bank.

`DCPV` stores the native payload beside the original animation metadata and RGB fallback frame. Compatible loads upload twiddled bytes through GLdc. Requests for CPU pixels and other texture settings can use the original RGB frame. The archive comparison recovered all 22 fallback entries byte for byte and found matching metadata and CRCs for the other 2,245 entries. The base archive grew by 55,875 bytes.

```text
python prepare_stock_ram_gro.py stock/1_00c.gro prepared/1_00c.gro --karnak-textures stock/Levels/12_Karnak.wld --pvrtex /path/to/pvrtex
```

## Load and VRAM results

Times use guest VBlanks at 60 Hz. Texture VRAM is the allocator's reported texture heap usage. The first gameplay frame is the first frame marked by the replay harness.

| Measure | Control | Prepared | Change |
| --- | ---: | ---: | ---: |
| World-texture phase | 71.8 s | 27.3 s | 44.5 s faster |
| Level request to world ready | 431.5 s | 385.4 s | 46.1 s faster |
| Level request to first gameplay | 469.6 s | 423.6 s | 46.1 s faster |
| Texture VRAM after world-texture phase | 2,271 KiB | 2,197 KiB | 74 KiB saved |
| Peak reported texture VRAM during load | 3,855 KiB | 3,776 KiB | 79 KiB saved |
| Minimum heap-ceiling headroom through first gameplay | 1,316 KiB | 1,324 KiB | 8 KiB more |

GLdc logged 20 VQ and two PAL8 uploads. Nineteen VQ uploads and one PAL8 upload occurred in the world-texture phase. The final VQ and PAL8 uploads occurred later in the level load. At stock dimensions, the 22 native payloads total 58,688 bytes in VRAM, compared with 139,904 bytes for the stock 16-bit base levels. That is 81,216 bytes of texture payload saved, consistent with the peak difference. This timing reflects the end-to-end prepared texture path, including shorter frame reads and skipping the runtime pixel conversions.

## Matched views

The comparison used two 640×480 captures from the same player position and view angles in both runs. The position was approximately `(789.50, 2.00, 2047.65)`. The first view faced the entrance door and the second looked left and down across the wall and floor. Both games were paused at capture. The full frames include animated pickups and torches, weapon idle animation, and serial overlays from different times. The static crops avoid those areas.

| Static crop | Mean absolute RGB error, 0–255 | PSNR |
| --- | ---: | ---: |
| Entrance lintel, x 237–390 and y 98–148 | 0.727 | 46.85 dB |
| Side-wall view floor, x 28–266 and y 310–421 | 0.166 | 55.94 dB |

The paired captures show small color and edge differences on the stonework, with the same texture orientation and material placement in these views. Whole-frame mean absolute RGB error was 1.817 for the entrance and 1.553 for the side-wall view.

| Capture | Control PNG SHA-256 | Prepared PNG SHA-256 |
| --- | --- | --- |
| Entrance | `131098216683eeeb450106a1f9cac5444e27a8b1d716df857b6f7253788f8fdf` | `6d087e3f2a3435a4b64f61512a39552aa20234cab516d2931cf39a8e7b986692` |
| Side-wall | `98ccc42a0c15784c1e95727cad1e8e7d84480a4c19e43027a0862409e694bc0f` | `0a648d4c78f4a0b71926e4b0a557f3ff8d2dc181b0d848a6b05040ff8b0742ff` |

The prepared archive is opt-in. The scope of the measurements is one Flycast load per disc and two matched Karnak views.
