# b666 retail speed candidate on stock 16 MiB

**Burn hold.** The exact image failed the Hatshepsut → Stop Game → Karnak check. The requested heap break was `0x8cff4000` with the break at `0x8cfef000`, a 20 KiB request and 16 KiB beyond the stock ceiling. The failure occurred after Karnak world precaching and before its first gameplay frame. The candidate remains an emulator diagnostic until this is resolved.

- Build 666, `dd2e31ca83dfbcc2461663e389bf32f0589aa5a2`, clean `dreamcast-retail-speed-candidate` checkout. The first Flycast guest log line identified the same build, commit and branch.
- CDI SHA-256 `675d57b39e62eb8505ca418933d1f7ec89753d5e55f8dd70008bf01f33b2b47e`. The package readback verified 201 files and the boot sector against staging. Matching ELF, link map, exact DCOPTS/DCLEVELS and a build record are beside the local image.
- Repository stock options plus `clipsectorbox clipbrushbox fastmarkerscan visraycache`. Allocator tracing and legacy profiling were compiled out. The nightly wrapper could not stage files through MSYS on this machine. Native staging used its same inputs and ISO/CDI flags, and reused the verified T-SSAM1 retail boot sector when the installed makeip executable failed to load.

| Stock 16 MiB Flycast check from the exact CDI | Result |
| --- | --- |
| Cold Karnak launcher sequence | Tommy Gun → Grenade Launcher → Rocket Launcher all equipped and movement advanced afterward. A limited inventory fixture forced the exact sequence through controller inputs. |
| Cold Karnak Werebull shotgun | Reached 39.3 map units from the Werebull. The Single Shotgun equipped and the game advanced another 30 frames. The approach had switched off the empty launcher, so the final switch started on the Grenade Launcher. |
| Hatshepsut → Stop Game → Karnak → Stop Game → Continue | Hatshepsut reached gameplay and returned to the menu. The next Karnak load failed at VBlank 23724, frame 4087, before gameplay. The second Stop Game and Continue legs could not run on that checkpoint. |
| Sand Canyon large health | The authored touch field spawned Health Item 2968. The player returned to it and collected it, raising health from 50 to 100. The 50-health starting value was a Flycast fixture. No ZIP error occurred. |
| Pyramid opening, probes off | 4.875 FPS and approximately 98% game speed over 24 guest seconds in the live 20-Kleer pileup. This scene began with more enemies than the nine-Kleer benchmark. |
| Metropolis bend, probes off | 7.97 FPS at 99% game speed over 490 guest ticks with all four speed switches. A VMU checkpoint was used to resume traversal before the bend. This live encounter is separate from the earlier matched-state benchmark. |

The render-type visibility invalidation follow-up was built separately on the memory integration branch. The retail artifact uses the approved base commit.


## Warm-load fix on the same game data

The b666 executable was built from a base that lacked the opt-in Stop Game renderer trim and the component-asset cleanup. The Flycast retest used `dd2e31c` plus those two existing fixes (`3d91438`, `4dd95dd`). Its emulator-only GDI retained the original b666 game data and boot sector. It enabled `trimmenumemory` alongside the same four speed switches. The integrated memory branch already had renderer trim, so the only new change there restores the opt-in component cleanup ([commit 486040a](https://github.com/sg2anubis/SeriousSamClassic/commit/486040ae4addcb1976953e5bac9e3c67ca19427d)). The guard remains Dreamcast single-player with the existing switch enabled.

| Stock 16 MiB Flycast leg | Result | Heap growth room after the opening camera |
| --- | --- | ---: |
| Cold Karnak | Gameplay confirmed at VBlank 13281 | 764 KiB |
| Hatshepsut → Stop Game → Custom Level Karnak (Normal) | Gameplay confirmed at VBlank 23531 | 276 KiB |
| Karnak → Stop Game → VMU Continue | VMU reported the Karnak checkpoint. Gameplay confirmed at VBlank 35431 | 236 KiB |

After Hatshepsut, Stop Game returned 756,168 B of renderer scratch and 2,239,280 B from entity-class components and unreferenced stocks. The model count fell from 21 to zero. After Karnak, it returned 270,248 B and 2,627,664 B respectively, with models falling from 53 to zero. These are net live-heap releases. Growth room in the table is the distance to the stock break ceiling and excludes already committed free blocks.

The original b666 CDI remains on burn hold. This retest verified cold entry and the warm reload/Continue path in Flycast. Retail validation and the separate late Karnak combat allocation issue remain open.
