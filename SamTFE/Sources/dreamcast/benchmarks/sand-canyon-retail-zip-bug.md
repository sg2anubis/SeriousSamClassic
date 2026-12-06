# Bug report — Sand Canyon ZIP failure on retail Dreamcast

**Status:** Open. Reported once on a retail Dreamcast. The saved image and sound passed verification. The full retail combat state has yet to be reproduced in Flycast.

**Build:** SSTFEDC_16MB_Hatshepsut_Makeover.cdi, 379,419,124 bytes. SHA-256 e7a941d13b6575b92afa41b67e1cc4bf556240dad4283bd90029f77d88c6558e.

## Reproduction

1. Boot the makeover CDI on a stock retail Dreamcast.
2. Play the campaign into its second level, Sand Canyon.
3. Fight through the reported large wave and continue toward the next area.

The exact position and move before the failure were not recorded. Sand Canyon touch field 1071 targets trigger 439 and copier 444 spawns a large health item. The photographed stack is consistent with that spawn.

**Expected:** The item appears and gameplay continues.

**Actual:** The game stops on a blue fatal error screen naming /cd/1_00c.gro/Sounds/Items/HealthLarge.wav. The exact zlib result is cut off. The preceding line reports 8760 KB in use, but the photo does not preserve the free-space number.

## Verification and controls

- All 2,267 archive entries passed CRC verification. The Dreamcast ADPCM header and payload lengths matched.
- The exact image booted in 16 MiB Flycast. A smaller emulator fixture fired the authored spawn and successfully read the entire archive member. It does not reproduce the retail fight or physical optical drive.
- An emulator-only negative control corrupted a copy of that member. The new diagnostic displayed ZIP -3 and the failed operation. That result identifies the deliberate corruption only.
- The continuous campaign run uses the original verified CDI, Normal, the usual `please god` test setup, and real level exits. It does not include a diagnostic executable.

## Evidence

- [Archive and emulator benchmark](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-healthlarge.md)
- [Crash-screen diagnostic test](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-zip-crash-detail.md)
