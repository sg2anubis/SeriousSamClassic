# Karnak CD-R layout trial

Sega describes the Dreamcast's optical drive as using constant angular velocity. At constant RPM, the pickup crosses more track length per second at greater radius. Sega's GD-Workshop guide also describes placing the executable toward the outside on mastered GD-ROMs. A self-boot CD-R uses a different format and may have different transfer behavior. The hardware test below measures that difference directly. [Sega hardware specification](https://segaretro.org/images/8/8b/Dreamcast_Hardware_Specification_Outline.pdf#page=35) · [Sega SDK guide](https://github.com/Kochise/dreamcast-docs/blob/master/SDK/EXES/INSTALL%20KATANA%20SDK/INPUT/R10.1_000518/GetStart.txt)

## What to move

1. The first layout prioritizes `1_00c.gro` and pairs it with `Levels/12_Karnak.wld`. The GRO is the physical ISO file holding the launcher assets and much of the world's shared data. The loose `.wld` is read during world loading, and earlier profiles found disc waits during this phase. Keep the boot executable at its original LBA for this trial and keep the entire baseline asset and configuration set. [Prepared load benchmark](flycast-prepared-loads-3cc44a8.md)
2. If the first-switch pause remains large or the retail trace shows seeks between assets, investigate ZIP member ordering within `1_00c.gro` separately. The first candidates are both launchers' `Body.tex`, then the grenade `MovingPipe.tex`, rocket `RotatingPart.tex`, and matching first-use model and sound files supported by read logs. In the earlier whole-sector combat replay, these four textures still used 117 VFS calls and about 0.65 s of measured emulated GD-ROM wait. The two body textures alone accounted for about 6.65 s of original-read wait. Those numbers rank candidates and do not predict retail gains. Keep compression and extracted bytes the same while changing member order. [Karnak read trace](flycast-karnak-disc-reads.md)
3. `1_00_music.gro` and `SE1_10b.gro` are useful controls. This layout moves them inward as a side effect. Time the boot and check music continuity as well as Karnak. If retail traces show regular jumps between music, world data and both archives, group the concurrently read set before testing more padding.

ISO sort lists place whole files. They cannot move a member inside a GRO. A faster location may shorten a disc stall, but does not change RAM use by itself. Treat stored launcher entries, bounded streaming and read-ahead as separate tests with their own memory measurements. Defer changing launcher compression until the FPSCR hardware test is understood.

## Layout-only prototype

Control is the verified `hardware-b652-fpscr.cdi` in Troubleshooting. The candidate `hardware-b652-fpscr-karnak-outer.cdi` was made from its existing stage and boot sector, with the usual DreamSDK `mkisofs -C 0,11702 -V SERIOUSSAM -G … -r -J -l -joliet-long` and `cdi4dc`. Add `-sort` with the following weights, using paths as seen by `mkisofs`. Higher weights come first, so the negative weights place Karnak and the main archive late. [cdrtools README.sort](https://sources.debian.org/src/cdrtools/4:2.01%2B01a01-2/mkisofs/README.sort)

```text
stage-hardware-b652-fpscr/1ST_READ.BIN 1000
stage-hardware-b652-fpscr/Levels/12_Karnak.wld -999
stage-hardware-b652-fpscr/1_00c.gro -1000
```

Readback matched the baseline's 201 regular files by SHA-256, the complete `IP.BIN` payload, and its ISO volume size of 162,483 sectors. No pad file or asset rebuild was used. The different container hashes reflect the different sector layout and image serialization. Table entries show logical 2,048-byte sectors in the same self-boot data session.

| File or member start | Baseline LBA | Prototype LBA |
| --- | ---: | ---: |
| `1ST_READ.BIN` | 11,787 | 11,787 |
| `Levels/12_Karnak.wld` | 155,751 | 84,380 |
| `1_00c.gro` | 13,300 | 88,646 |
| Grenade launcher `Body.tex` compressed payload | 33,147 | 108,493 |
| Rocket launcher `Body.tex` compressed payload | 34,545 | 109,891 |
| `1_00_music.gro` | 98,704 | 13,315 |
| `SE1_10b.gro` | 133,790 | 48,401 |

The relocated Karnak world ends at LBA 88,645, immediately before the GRO. Both launcher bodies shift by 75,346 sectors, about 147 MiB of data position, with the same spacing within the archive. The world itself moves inward. This trial measures the combined placement and grouping change. The GRO ends near the last recorded data on this image. A CD-R with more capacity still has unrecorded space beyond it. The prototype SHA-256 is `75318be10893fc1ed7bb2f1072ddb3054a67528b6243794e7780c885717b7c7b`.

## Flycast validation

Stock 16 MiB Flycast loaded Karnak from both images. Both logged world-ready at replay vblank 10,652 and controllable gameplay after the briefing at vblank 11,420. The prototype equipped Tommy Gun (6), Grenade Launcher (9), Rocket Launcher (8), then completed 160 vblanks of forward input with the rocket launcher equipped. The same emulator-only three-weapon selection fixture was used in both runs, with inventory restored before movement. The prototype recorded zero FPU traps and zero slot traps. These are compatibility checks. No optical speed or RAM savings were measured.

## How to test on hardware

1. First establish the FPSCR result on the existing control disc. Then compare the control and layout variant on the same Dreamcast and stable controller/VMU setup, using similar blanks and the same burner settings. Use three cold runs per disc, alternating discs to reduce drive warm-up bias. Use the same Karnak Normal route and settings in every run.
2. Record time from difficulty confirmation to the first controllable frame. Record separate first-switch times from confirmation to the equipped Grenade and Rocket Launchers on **Tommy Gun → Grenade Launcher → Rocket Launcher → forward**. Keep screen recordings if available. Check for failed or retried loads, audio stalls, and whether the full route completes. Compare median and range. Check the 16 MiB heap watermark if logging is available. Flycast is for image, load and route checks, since its read timing does not measure the spindle or pickup.
3. If physical placement looks useful, isolate the effect with a matched-padding pair. Use the same modest pad in both variants, positioned after the gameplay assets in one build and before those assets in the other, with the executable still first. Verify the actual sector shift and preserve the relative spacing of the gameplay files. That tests radius while controlling for grouping and total disc size. Compare ZIP member grouping in a separate no-recompression test.
