# Retail makeover CDI archive investigation

Retail report on 2026-12-05. The owner identified `SSTFEDC_16MB_Hatshepsut_Makeover.cdi` and reported a crash on the second campaign level after a large wave. The photo identifies a zlib error involving `/cd/1_00c.gro/Sounds/Items/HealthLarge.wav`. The diagnostic suffix with the precise zlib reason is clipped.

## Disc and sound verification

- The copy in `D:/DCprojects/disk/Troubleshooting` is 379,419,124 bytes and matches the published SHA-256 `e7a941d13b6575b92afa41b67e1cc4bf556240dad4283bd90029f77d88c6558e`.
- Extracted `1_00c.gro` from the CDI data track at LBA 82593. It matches the packaged archive byte for byte. All 2,267 ZIP entries pass their CRCs.
- `HealthLarge.wav` is DEFLATE, with 11,982 compressed bytes and 14,528 archive payload bytes (CRC32 `fbe97427`). The payload occupies CD LBAs 104577–104583. Its Dreamcast ADPCM payload has 28,900 samples at 22,050 Hz and 14,464 padded bytes, consistent with the encoder and stream header.
- Sand Canyon field 1071 targets trigger 439, which dispatches Copier 444 to spawn health entity 438. The pictured stack words resolve near entity component acquisition, trigger dispatch, and `CCopier::TeleportEntity`. The screen reports sampled code addresses without unwound frames. Together this is consistent with the sound loading while spawning the item.

## Exact CDI on stock 16 MiB Flycast

- Opening Sand Canyon passed the 45-second idle window. The straight replay reached x 215.0, z −106.0 and finished the 95-second gameplay window. The waypoint attempt stalled near x 214.9, z −101.0. No read of `HealthLarge.wav` was logged during either moving replay. Both used Flycast fast-disc mode.
- Hatshepsut → Stop Game → Custom Level Karnak → Stop Game returned to the main menu twice. The first Karnak load reached gameplay and peaked at heap break `0x8cfdb000`, **84 KiB** below the `0x8cff0000` ceiling. This measures heap growth room. The replay harness began an extra load after recording the final menu return, and that extra load is excluded. VMU setting remained at its image default.

## Targeted spawn replay

A separate emulator-only GDI moved touch field 1071 to the straight approach path. The authored trigger, Copier, sound data, archive bytes, and executable were preserved. It used stock 16 MiB Flycast and a diagnostic invulnerability flag for consistent traversal. All 13 archive reads completed at VBlank 7336, totaling **12,012 of 12,012 requested bytes** across the local ZIP header and payload. The run continued after the sound read and finished its 35-second gameplay window without a ZIP error. This shorter fixture does not reproduce the retail fight or the physical optical read.

The file verification establishes integrity of the saved image. The reported physical disc and the precise run-time zlib error remain unverified. No new CDI was built.
