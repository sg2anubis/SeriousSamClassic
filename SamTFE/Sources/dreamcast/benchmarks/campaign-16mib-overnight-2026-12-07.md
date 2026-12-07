# 16 MiB campaign continuation through 7 a.m. Eastern

Started the evening of December 6 from the Metropolis VMU checkpoint on the existing makeover CDI (SHA-256 e7a941d13b6575b92afa41b67e1cc4bf556240dad4283bd90029f77d88c6558e). Previous verified native exits remain in the GitHub December 6 handoff report.

- 16 MiB Flycast, Normal, the same disc and checkpoint. The route uses the game's god cheat to keep combat deaths from interrupting the memory test.
- Open level at start is Metropolis. Remaining main route is Metropolis, Alley of the Sphinxes, Karnak, Luxor, and The Great Pyramid. Moon Mountains and Sacred Yards are optional authored branches.
- Emulator deadline 07:00 Eastern on December 7. No new CDI.

## Metropolis bridge

- Two normal-input bridge attempts reached the timed platform but fell into the spike pit. The first was restarted through the native VMU Continue menu. The stock guest remained responsive on both attempts.
- For campaign coverage, the second fall was recovered with one in-game `please ghost` toggle pair. Collision was restored on the far bank before continuing. This run does not validate an unassisted bridge crossing.
- Through recovery, minimum sampled heap-growth headroom was 2,684 KiB below the stock ceiling (break `0x8cd51000`). Activity-adjacent samples averaged 11.42 FPS. The lowest logged active status was 1.2 FPS at 31% game speed in the Kleer alley.

## Verified native exit to Alley of the Sphinxes

- Metropolis cleared its final arena and triggered the game’s authored exit. The Alley loaded and native movement reached x=2110, after starting close to x=2386.
- Gameplay in Metropolis itself reached a break of `0x8ce90000` before the exit, leaving **1,408 KiB** to `0x8cff0000`. Activity-adjacent FPS averaged **11.8**. The lowest active report was **1.2 FPS** at **31% game speed** in the Kleer alley.
- Earlier ghost recovery was applied twice because enemy knockback put Sam back in the pit after the first rescue. Both uses were toggled off on the far bank. All arena fights and the actual exit used normal collision.
- Exit/load evidence: `event 4868 291800 SSDC: transition world: Levels/11_AlleyOfSphinxes.wld` and `campaign-world 294948 Levels/11_AlleyOfSphinxes.wld`.

## Alley of the Sphinxes to Karnak

- All four rune registrations were confirmed (counter reached zero). The Golem split into smaller Golems; the game fired its native transition at vblank 410020. Alley gameplay had a low of 4.9 FPS and averaged 11.27 FPS around active inputs, with 1,408 KiB minimum sampled heap growth room.
- Karnak stalled in loading entities at 25%, then failed an 8,192 B allocation at vblank 416108. Exact build symbolization maps `0x8c1b7740` to `CTFileStream::Open_t` (near `Stream.cpp:1063`). Break was `0x8cfef000`, with 4 KiB of growth left. Requested `0x8cff1000`, 4 KiB past the ceiling. Last allocator status reported 67 KiB free inside the heap. The load did not reach a playable Karnak frame.
- The VMU remained at Alley. Continued coverage uses a fresh emulator profile, the exact same disc, and a direct Karnak start. Any later results are a separate leg.

Cold Karnak reached gameplay at vblank 10930. At entity-load 0% and 25%, the guest logged 4,320 KiB and 2,852 KiB to physical RAM, versus 1,536 KiB and 384 KiB in the native transfer. The cold advantage at those observations was 2,784 KiB and 2,468 KiB. Both runs used the same disc and 16 MiB, so the load failure depends on the prior session state. The old image reported 87 models / 2,646,036 B immediately after releasing the previous world's unused stock, before 1,616,304 B of transition weapon-stock release. These counters describe lifecycle stages and do not identify individual objects retained at the point of failure.

## Cold Karnak cutscene failure

- The cold start played through the entrance, the obelisk courtyard, and two side switches. The third switch triggered a cutscene in the Temple of Ra. At vblank 83040 the run failed a 25,600 B allocation. The break was 0x8cfec000 and asked for 0x8cff2000, 8 KiB past the stock ceiling. ELF caller 0x8c11f3aa resolves to CParticlesHolder::RenderParticles, inlined from Particles_SandFlow at Particles.cpp:2017. The last pre-cutscene status was 124 KiB left to physical RAM.
- This cold-start gameplay failure is separate from the Alley → Karnak entity-load allocation. The exact same CDI was then booted into Luxor to keep playable-route coverage moving.

Luxor cold route depleted all shells, bullets, and rockets near the Gold Heart courtyard. Used the game's giveall test cheat to keep combat and memory coverage moving.

Luxor Gold Heart was collected through the authored switches and upper walkway. A fall put Sam below the normal return terrace and the reverse-route door was closed. Used a short ghost recovery to get onto the terrace, turned ghost off before the authored return door, and used normal movement into the Feather branch. Evidence: Luxor short upper-terrace recovery starts [161.5246124267578, 0.002631346695125103, 85.99740600585938, -4.882239818572998, -0.00013825712085235864, 0.0002002236869884655] / Luxor normal collision restored before the Heart exit [159.8303985595703, 6.001091003417969, 65.61650085449219, 57.867984771728516, -0.00024130642123054713, -3.123675560345873e-05] / Luxor returned through the native Heart doorway [198.9239044189453, 4.006528854370117, 3.9558544158935547, 141.1437225341797, 2.7678158858179813e-06, -0.00024330282758455724] 65536.

## Luxor obelisk courtyard allocation failure

- Collected the Feather of Truth from the authored pickup, then spent both keys at the central gate. Collected and spent Gold Ankh at the obelisk approach. Brief ghost assists recovered ledge falls and the spike pit, with collision restored before pickups and further combat.
- The run reached the obelisk approach with 72 KiB left to physical RAM as reported by the game, and ~8 KiB to the stock application ceiling during that sample.

- Luxor recorded an allocation-growth failure during combat at the obelisk approach, vblank 307872. The break was 0x8cfee000 (8 KiB growth room), the allocator asked to grow 36,864 B to 0x8cff7000 (28 KiB over the application ceiling), and the most recent heap status showed 54 KiB free inside the heap. No fatal caller or crash screen was logged. The guest continued rendering after the allocation failure until the runner stopped this leg, so the result is a failed memory check without a proven guest crash. The final arena and level exit are unverified.

## The Great Pyramid final arena allocation failure

- A fresh 16 MiB start of the same CDI reached gameplay and loaded the first arena. The direct start used giveall to approximate carried weapons, plus resupplies when the automated route exhausted rockets. A single ghost toggle pair freed the player from the Kleer pileup by the closed gate at z≈−223. Collision was restored in the same arena around z≈−196, then the route cleared the remaining Kleers and naturally advanced to Werebulls. No doors or wave triggers were skipped by the assist.
- The lowest reported status so far was 0.9 FPS at 24% game speed. During the pileup a nearby sample averaged 1,000.2 ms/frame, with 867.3 ms game, 115.8 ms draw and 17.1 ms swap/PowerVR. The Werebull fight reached a break of 0x8cf93000, 308 KiB under the stock ceiling.

- The full opening arena cleared naturally (Kleer, Werebull, Bio-Mechanoid, final Kleer wave). The authored gate opened near z=−224 and the chase continued under normal movement. Sam reached the top of the ramp, continued through the timed door, and the native cutscene took him to the final arena y=192. A Fire/Use press skipped the rest of the cutscene.
- Great Pyramid exhausted memory at vblank 158802–158804 around (−75, 192, −1303), while logging spaceship Fillin.mdl, BeamMachineRim.mdl/.tex, and BeamMachine.mdl as not precached. The final break was 0x8cfef000 (4 KiB stock headroom). The allocator asked for 16,384 B of growth to 0x8cff3000 (12 KiB over the stock ceiling). The last live allocator print said 215 KiB free inside the heap. No exact failed asset or symbolized allocation caller is verified. The run ended before the four-ring boss fight.
- Great Pyramid averaged 7.2 FPS around active inputs and logged a low of 0.9 FPS at 24% game speed.

## Moon Mountains native exit

- Cold-started at 16 MiB, reached the last cave, and used the native exit into playable Oasis. Several missed platform or lower ledge crossings were recovered using paired ghost toggles. One rescue skipped part of the upper waterfall rim after repeated falls. Collision was restored for the lake descent, swimming, cave switch, fights, and native exit. God and giveall were used. The scripted controller stopped on a stale waypoint after the level changed. Read-only data confirmed Oasis was running.
- 14.39 FPS active-adjacent average, low 3.4 FPS at 62% game speed. Minimum sampled stock growth room 4424 KiB. No allocation failure in the completed leg. Trace campaign-world 5366 Levels/05_MoonMountains.wld / event 1527 91512 SSDC: transition world: Levels/06_Oasis.wld / campaign-world 95288 Levels/06_Oasis.wld.

## Sacred Yards native exit

- Cold 16 MiB start on the same disc. Completed the normal underwater tunnel, all four entrance statues, three reversed-gravity switches, and all three water valves. Both Sphinx items were collected (bits 786432), and the native shrine exit loaded a playable Great Pyramid. Used god and giveall, plus paired ghost assists to reach the first pedestal, water ledges, and return from the pool. Collision was restored for switch and key interactions, combat, and the final native exit.
- 11.5 FPS active-input-adjacent average, low 3.3 FPS at 82% game speed, 244 KiB minimum sampled growth room below the 16 MiB ceiling. No game allocation failure. Trace campaign-world 6531 Levels/14_SacredYards.wld / event 3385 202856 SSDC: transition world: Levels/15_TheGreatPyramid.wld / campaign-world 206878 Levels/15_TheGreatPyramid.wld.

## Follow-up on the existing b658 + 3800fce emulator GDI

- 16 MiB Flycast, Reios, fast reads off. Existing fixed GDI's matching Release ELF retains the d5ea004+ build stamp because it was compiled before the identical source was committed. This is an emulator-only comparison with a different build and recipe from the Makeover CDI. No new CDI.
- Cold Karnak booted and passed the first render, then failed before the third-switch cutscene while loading minigun assets. The allocator rejected 8,192 B of growth from 0x8cfef000 to 0x8cff1000. The 5,056 B new request at 0x8c04ec44 resolves to ModelMipInfo::Read_t. Last complete heap walk at vblank 43363 had 33,696 B total free and largest 4,248 B (52 KiB growth left at that sample). The break reached 4 KiB growth room at the failure around 43444. The failing asset log named MiniGun.mdl, Barrels.mdl and Barrels.tex as not precached, but it does not identify the exact file entry associated with the failed model allocation. This route had a test ammo refill and grenade/rocket inputs near the first gate. The original SandFlow cutscene is still unverified on the fixed build.

### Native Alley → Karnak retest

The existing b658 + `3800fce` Stop Game GDI started from a copied Alley VMU checkpoint on 16 MiB Flycast with Reios and fast reads off. It cleared the four rune objectives and Lava Golem fight and fired the native exit into Karnak at vblank 127596, carrying the player into the load. This was a resumed leg, starting in a fresh emulator process.

After releasing the previous world's unused stock, the transition still reported 84 live models and 2,519,445 B of model data. Karnak got to 75% of entity loading, compared with 25% on the earlier Makeover leg. The builds, data recipes, prior session state, and disc-read settings differed, so the percentage change cannot be attributed to the trim alone.

At vblank 135832 the allocator rejected a 32 KiB heap growth from `0x8cfec000` to `0x8cff4000`. It had 16 KiB left to grow and needed 16 KiB more than the stock ceiling allowed. The last complete pre-failure heap walk, nine vblanks earlier, found 7,424 B free with a largest contiguous block of 6,672 B. The failed transition printed a missing-file message for `Models/IHVTest/CurvedSurfaces.mdl` after the allocator rejection. That same load had already logged compacting the model, and the exact failed allocation caller was unavailable. Karnak never reached gameplay and the engine began restoring Alley.

The 7 a.m. Eastern cutoff passed with Karnak, Luxor, and The Great Pyramid still unfinished. Both secret-map exits were exercised. A second fixed-build cold run through the SandFlow cinematic remains pending. The benchmark covers 15 maps and 12 native exits across multiple legs.

## Campaign coverage on the existing Makeover CDI

| Map | Result | Input-adjacent FPS | Minimum sampled stock heap growth room |
| --- | --- | ---: | ---: |
| Hatshepsut | Native exit into Sand Canyon | 20.0 | 3,964 KiB |
| Sand Canyon | Native exit into Tomb after VMU resume | 16.2 | 3,676 KiB |
| Tomb of Ramses | Native exit into Valley after VMU resume | 17.4 | 2,032 KiB |
| Valley of the Kings | Native exit into Oasis with weapon-cache pressure enabled | 16.7 | 228 KiB on completed replay |
| Moon Mountains | Native exit into Oasis, with traversal assists | 14.39 | 4,424 KiB |
| Oasis | Native exit into Dunes | 21.0 | 228 KiB inherited |
| Dunes | Native exit into Suburbs | 13.4 | 228 KiB inherited |
| Suburbs | Native exit into Sewers | 9.9 | 228 KiB inherited |
| Sewers | Native exit into Metropolis after VMU resume | 15.9 | 228 KiB on original entry and 5,876 KiB in the resumed final pool |
| Metropolis | Native exit into Alley, with spike-pit recovery | 11.80 | 1,408 KiB |
| Alley of the Sphinxes | Native exit fired. Karnak failed during loading | 11.27 | 1,408 KiB before the transfer |
| Karnak | Cold test failed at the third-switch SandFlow cutscene | 14.28 | 16 KiB |
| Luxor | Cold test stopped after a heap growth rejection near the obelisk | 11.88 | 8 KiB |
| Sacred Yards | Native exit into playable Great Pyramid, with traversal assists | 11.50 | 244 KiB |
| The Great Pyramid | Cold test failed when the final arena began loading spaceship assets | 7.20 | 4 KiB |

The first eight main-route results are from the [previous campaign benchmark](https://github.com/sg2anubis/SeriousSamClassic/blob/285f11ab3cd5b501326100324cfa53858fff9bb9/SamTFE/Sources/dreamcast/benchmarks/makeover-campaign-handoff-2026-12-06.md). This round covered the rest on multiple legs. Successful native exits illustrate level progression. The continuous chain stopped at Alley → Karnak in the Makeover image. Flycast FPS and heap readings are emulator measurements.
