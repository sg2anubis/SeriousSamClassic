# Karnak retail Disc B crash and diagnostics

## Disc B weapon-cache comparison

The owner reproduced the retail address error on both discs with PC `8c139c50`, PR `8c139c4a`, and fault address `7f61b56a`. I replayed the exact prepared b652plus Disc B CDI and matching ELF in stock 16 MiB Flycast. Both arms booted directly to Custom Level Karnak on Normal. The harness changed the per-level cache flag before gameplay in the off arm. The controller selected weapons, fired, and moved. Neither arm reproduced the retail address error.

| Measure | Weapon-cache release on | Weapon-cache release off |
| --- | --- | --- |
| Uncached grenade launcher | Loaded and fired | Loaded before the later allocation failure |
| Sweep and movement | Completed | OOM on a 3,744-byte allocation in `ModelMipInfo::Read_t` |
| Minimum margin to the stock heap ceiling | 356 KiB | 4 KiB before the failed grow |
| Game thread stack | 24,880 of 49,152 B used | 24,880 of 49,152 B used |

The enabled run logged a 182,592-byte weapon-stock release after loading the launcher, close to 182,520 bytes on the owner's Disc B. The off run reached `0x8cfef000` and the allocator refused a grow to `0x8cff0000`. This shows why disabling the release is useful as a diagnostic and costly in a longer fight.

## What the fault tells us

In the retail ELF, `ActiveActions` returns just before `ApplyAction` loads the player's wounded-time field with `fmov @r1,fr1`. The instruction computes `r1 = r8 + 384`, which implies `r8 = 7f61b3ea` at the reported fault. `r8` should hold the player pointer. The evidence is consistent with a saved-register overwrite or a stack restore at the wrong offset. The independent gameplay stack and its measured watermark give no indication that the heap break met the game stack.

One specific restore hypothesis is testable. The epilogue restores PR, then uses four floating-point post-increment loads before restoring seven general registers. If the SH-4's FPSCR.SZ bit changed from 0 to 1 before those loads, the four loads would advance SP by 16 extra bytes. PR could still be correct while `r8` comes from the wrong slot. Normally the old PR would be at SP−48 after this call. With the extra 16-byte advance it would be at SP−64. Both addresses are relative to SP at the reported fault. This is a hypothesis pending a real hardware sample. [Renesas SH-4 software manual](https://www.renesas.com/en/document/mas/sh-4-software-manual?r=1055166#page=147)

The diagnostic adds exception-time R8, SP, FPSCR, and the SP−48/SP−64 words to the TV screen. Serial also prints SR, R8–R14, and the 16 preceding stack words. It bounds stack reads by installed RAM. The rebuilt ELF retains the relevant epilogue, at new addresses. A Flycast smoke test reached the forced illegal instruction, but did not produce a readable guest exception screen. The retail crash photo is still needed.

## Test discs and the warm-load crash

Both diagnostic CDIs use one matching ELF and the original prepared Disc B game data. Both enable the existing `trimmenumemory` switch. Of the 201 files checked by reading back the disc images, the two diagnostics differ only in Karnak's `weaponcachepressure` token in `DCLEVELS.TXT`. The shared rebuilt executable is identical between them.

On the prepared diagnostic with cache release enabled, the separate Hatshepsut → Stop Game → Custom Level Karnak Flycast replay reached gameplay with **304 KiB** of minimum break headroom. The trim released **764,272 bytes**. The original warm OOM and fix comparison are in the [earlier benchmark](flycast-b652-karnak-hardware-crashes.md).

For the retail address error, start from a fresh boot into Custom Level Karnak, select and fire the grenade launcher, then move as in the owner's reproduction. Start with release on. If it stops, a photo of the whole screen preserves the registers and recent messages. Repeat on the release-off image. For the earlier OOM, use the release-on image for the Hatshepsut → Stop Game → Custom Level Karnak route. No overnight campaign was started.

| File | SHA-256 |
| --- | --- |
| Original b652plus Disc B CDI | `f1227634377770dca0e8bcee7a1492fd9ac3a6bdd6bb12baea5d31c6e53292fa` |
| Diagnostic CDI, release on | `8e711e145fc37cfda18691c4f929661770689fad1fd72f282a09b5583ebeafcb` |
| Diagnostic CDI, release off | `0cd21c5a0986851bbed5504f01051573460c160c66598cd23a96e29c8b284d9e` |
| Matching diagnostic ELF | `03066425b490377cd6322c0f1aa83469bf7075ed4c897e82aa0d0d1e57fa8074` |
