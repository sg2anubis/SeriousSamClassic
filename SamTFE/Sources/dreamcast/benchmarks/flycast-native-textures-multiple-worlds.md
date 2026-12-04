# Native world textures for more than one level

`prepare_stock_ram_gro.py --native-textures LEVEL.WLD ...` reads
the engine's `DFNM` filename dependencies from each world. It selects
material textures under `Textures/`, including custom directories, and
reserves background, detail, effect, interface, NETRICSA and stain assets
for their existing paths. Format checks limit selection to up to 20
large textures for VQ and four small textures for PAL8 per level. The
old Karnak flag keeps its original selection.

Hatshepsut and Sand Canyon were prepared together. Each selected
20 VQ textures, with one shared entry, so the archive contains
39 native payloads. The output passed its ZIP CRC check and kept
the original entry order. For every converted texture the
animation metadata and original RGB fallback recovered byte for byte.
A separate instrumented encoder-call test selected Karnak and
Sacred Yards, which shared eight entries, and verified one
conversion per unique entry. All 22 legacy Karnak selections
matched the previously prepared native payloads byte for byte.

| Level | VQ | PAL8 | RGB565 base bytes | Native base bytes | Estimated VRAM saved |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hatshepsut | 20 | 0 | 118,784 | 55,808 | 62,976 B |
| Sand Canyon | 20 | 0 | 147,456 | 59,392 | 88,064 B |

These estimates compare the selected base-level payloads at
the stock texture cap. VQ bytes include the codebooks and
alignment. The two per-level totals count their shared payload
once in each level's estimate.

## Flycast setup

The runtime ELF was the same `3cc44a8` release build used for
the [prepared-disc timings](flycast-prepared-loads-3cc44a8.md).
Runs used stock 16 MiB and fast GD-ROM, with the original world
file buffer from the isolation measurement and whole-sector
reads thereafter. The control disc has the same model and
audio preparation with only the legacy Karnak texture selection.

- Combined CDI SHA-256 `9d22fe4561b1c0882321661f5766bcd38ea65bb6650db31195663192cc229ed5`
- Combined base archive SHA-256 `500dcea60bb22ec8223f3973a53b4f7b20b996092bcddee7992e7f5cd0ec532e`
- Matching ELF SHA-256 `fa76bb76f42459ff613d83be8813b12e415f81081f73ef2636b0eb24fe6b781e`

## Flycast results

Both prepared levels reached gameplay and finished the short replay.
The logs confirmed all 20 selected VQ uploads in each level.

| Level and disc | World textures | World-ready | First gameplay | Texture VRAM at end of world textures | Minimum heap headroom to first gameplay |
| --- | ---: | ---: | ---: | ---: | ---: |
| Hatshepsut control | 22.20 s | 93.15 s | 107.15 s | 2,463 KiB | 5,036 KiB |
| Hatshepsut native | 14.00 s | 84.80 s | 98.78 s | 2,402 KiB | 5,040 KiB |
| Sand Canyon control | 15.07 s | 91.43 s | 97.62 s | 2,007 KiB | 5,232 KiB |
| Sand Canyon native | 5.33 s | 81.80 s | 88.00 s | 1,921 KiB | 5,232 KiB |

The observed texture-pool reductions were 61 KiB for Hatshepsut
and 86 KiB for Sand Canyon, consistent with the base-level payload
estimates. Times are guest VBlanks at 60 Hz from the level request,
except the texture phase, which uses its own start and end markers.
