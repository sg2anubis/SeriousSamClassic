# Prepared-disc loads on stock 16 MiB

Both levels used a single disc built from `3cc44a8`, with the
sector-read branch through `760ee16` and the ADPCM branch merged.
Flycast used 16 MiB and Fast GD-ROM loading. The tests started fresh
New Game sessions on Normal. A 48 KiB game stack and the compact,
segmented GLdc lists matched the previous campaign recipe.

- CDI SHA-256 `7a74815b9eb36459b0b50738718a88193d62fda80b2236aa410ce9b242bf030a`
- ELF SHA-256 `fa76bb76f42459ff613d83be8813b12e415f81081f73ef2636b0eb24fe6b781e`
- `1_00c.gro` SHA-256 `4a213908801e39fb567705fdf114afeba9567f8940ee3c4b980927610d6be740`

The disc used the usual projectile, NETRICSA, Fire02 and stored
Karnak archive settings plus `--adpcm-sounds --model-frames-8bit
--karnak-textures Levels/12_Karnak.wld`. The archive shrank from
201,152,043 to 175,131,082 bytes. Comparison by entry confirmed 330
converted WAVs and 155 changed model entries. There were 22 native
Karnak textures (20 VQ and two PAL8). Hatshepsut shared the archive
and did not get a separate texture selection.

Whole-sector reads were enabled. The disc also enabled `profile`,
`brushstrips`, `directbrushes`, `inlinebrushbounds` and
`reuseindexeddefaults`. Read logging and the phase timers were
off. Run times are guest VBlanks divided by 60. Minimum heap
headroom is measured against the stock KOS ceiling of `0x8cff0000`,
after reserving the space below the physical RAM boundary.

## Results

The merged configuration reached the texture phase quickly, then
regressed in loose-world loading. While it was loading brushes,
the deepest sampled wait chains ran through `fseeko_r`, the stdio
refill, `ReadDiscSectors`, `iso_read` and `cdrom_poll`.

For the isolation run the Lua harness left the loose world stream on
newlib's original buffer when the world opened. It restored sector
reads at the start of world textures. The engine then used the same
prepared assets, sector reader and remaining disc options.

| Test | Request to world-ready | Request to first gameplay | World textures | Minimum heap headroom to first gameplay |
| --- | ---: | ---: | ---: | ---: |
| Earlier Karnak control (`82dccde`) | 431.5 s | 469.6 s | 71.8 s on equivalent control disc | 1,336 KiB |
| Prepared Karnak, original world-file buffer | 165.25 s | 171.47 s | 8.00 s | 584 KiB |
| Prepared Hatshepsut, original world-file buffer | 93.15 s | 107.15 s | 22.20 s | 5,036 KiB |
| Prepared Karnak, 16 KiB world-file buffer | Timed out | Timed out | 8.07 s | — |
| Prepared Hatshepsut, 16 KiB world-file buffer | 676.88 s | 691.08 s | 22.27 s | 5,036 KiB |

The isolated Karnak configuration reached its first frame
298.1 seconds sooner than the earlier control (63.5%). This
is a stack comparison covering the archive, sector changes and
other build differences. Its first post-briefing gameplay marker
was at 176.55 seconds from the request.

With the 16 KiB loose-disc stdio buffer active, Karnak spent
674.80 seconds in brush loading and reached 25% of entity loading
before the 1,100-second harness timed out. The last guest sample
was 1,057.7 seconds after the level request. Hatshepsut spent
319.47 seconds in brush loading and completed the level entry.
