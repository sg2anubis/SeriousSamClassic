# Campaign-wide native textures

One invocation of `prepare_stock_ram_gro.py --native-textures` supplied all
15 First Encounter worlds in campaign order. The input was the original
`1_00c.gro`. The preparation also used the campaign's stored-asset options,
ADPCM sounds and 8-bit model frames.

| Level | VQ | PAL8 | Base-level VRAM saved (bytes) | Material references skipped |
| --- | ---: | ---: | ---: | ---: |
| Hatshepsut | 20 | 0 | 62,976 | 26 |
| Sand Canyon | 20 | 0 | 88,064 | 16 |
| Tomb of Ramses | 19 | 0 | 72,192 | 11 |
| Valley of the Kings | 20 | 0 | 84,480 | 29 |
| Moon Mountains | 13 | 2 | 72,704 | 2 |
| Oasis | 20 | 0 | 91,648 | 15 |
| Dunes | 20 | 1 | 66,624 | 9 |
| Suburbs | 20 | 1 | 52,736 | 19 |
| Sewers | 14 | 0 | 57,344 | 11 |
| Metropolis | 20 | 0 | 59,392 | 31 |
| Alley of the Sphinxes | 20 | 0 | 55,808 | 20 |
| Karnak | 20 | 2 | 81,216 | 22 |
| Luxor | 20 | 1 | 55,872 | 36 |
| Sacred Yards | 20 | 1 | 80,960 | 19 |
| The Great Pyramid | 20 | 1 | 77,824 | 32 |

The estimates compare the selected native base levels with RGB565 at
stock dimensions. VQ includes codebooks and alignment. PAL8 hardware
palette banks are separate from the texture-pool bytes in the table.
The per-level estimates count shared textures in each level that uses
them.

The run produced 241 unique native entries. The exact
[per-world decisions](native-textures-all-worlds.tsv) include each
considered material reference, the chosen format or its skip reason, and
the payload sizes for converted entries. The selector leaves background,
computer, detail, effect, interface and stain textures on their existing
paths.

The output archive was 175,738,801 bytes. Native payloads added 663,594
compressed bytes over the same preparation with those RGB entries
untouched. That figure compares original and prepared entries with the
same ZIP method and archive metadata. The complete output passed its ZIP
CRC test and entry-order comparison. All 241 native entries retained
byte-identical animation metadata and original RGB fallback data.

Across the 15 maps, 156 material references fell outside the
per-world selection budget. Another 85 had the alpha flag, 42 had
intermediate dimensions, 12 had unsupported source layout or animation
metadata, and three were unsupported formats or effect textures. These
are counts of references by level, so a shared asset can appear several
times.

## Dunes on stock 16 MiB Flycast

Both replays started a fresh Normal game with Fast GD-ROM loading.
The prepared disc used the runtime merge `c7deaca`, which keeps
newlib's default loose-world buffer. The control used the previous
Karnak-only prepared archive and enabled sector reads after opening
the world stream with its original buffer. This compares the two
load configurations. The runtime merge and startup timing can also
affect the elapsed results.

| Measure | Karnak-only archive | Campaign archive |
| --- | ---: | ---: |
| Native uploads in Dunes | 2 | 21 |
| World-texture phase | 10.13 s | 4.07 s |
| Request to world-ready | 64.72 s | 49.57 s |
| Request to first gameplay | 76.72 s | 61.60 s |
| End-of-texture VRAM | 1,926 KiB | 1,862 KiB |
| Minimum heap headroom through first gameplay | 7,164 KiB | 7,160 KiB |

Both builds completed the eight-second gameplay check. The prepared
disc saved 64 KiB in the measured texture pool. Its archive SHA-256
was `f39557d2a9d9e5fbd579cf4465e00a6504469cf0b9b754ac6612bd91f7e7ee69`
and its CDI SHA-256 was
`6ad8c7a4e010e6cf89657da8a44ade4fe42f2f2278a3839eb0267a6cd8a07839`.
