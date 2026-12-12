Warning: a was declared with const; use let for reassignable variables.
# Continuous 16 MiB makeover campaign

One verified retail CDI in Flycast. New Game on Normal with please god. The original executable stays fixed. The tick-lock diagnostics are a separate test.

| Level | Campaign status | Minimum sampled gameplay heap growth room | Peak location |
| --- | --- | ---: | --- |
| Hatshepsut | Completed via real exit | 3,964 KiB | (-21.0, 32.0, -414.8), VBlank 64097 |
| Sand Canyon | Completed via real exit after VMU resume | 3,676 KiB | (−29.1, −12.5, 90.0) |
| Tomb of Ramses | Completed via real exit after VMU resume | 2,032 KiB | (135.11, 62.01, −334.44), VBlank 49465 |
| Valley of the Kings | Completed via the native Oasis exit with the live pressure-on setting | 228 KiB | East river bank during the rocket launcher cycle, renderer frame 52767 |
| Moon Mountains | Pending. The main run followed Valley’s normal Oasis route. | — | — |
| Oasis | Completed via native exit to Dunes | 228 KiB | Whole level, inherited the Valley heap break |
| Dunes | Completed via native exit to Suburbs | 228 KiB | Inherited heap break held throughout level |
| Suburbs | Completed via native exit to Sewers | 228 KiB | Inherited heap break held throughout level |
| Sewers | Completed via native exit to Metropolis | 5,876 KiB on the VMU-resumed leg | Resumed at Sewers start after host exit. Earlier inherited 228 KiB segment did not reach the exit. |
| Metropolis | Pending | — | — |
| Alley of the Sphinxes | Pending | — | — |
| Karnak | Pending | — | — |
| Luxor | Pending | — | — |
| Sacred Yards | Pending | — | — |
| The Great Pyramid | Pending | — | — |

## Failure evidence

No crash logged as of this checkpoint.

## Restart from the in-game VMU checkpoint

The first Flycast process ended in Sand Canyon after the controller failed to reach the upper-gallery waypoint. The game log has no fatal error. The next 16 MiB session uses the same verified makeover CDI and a copy of the previous VMU. Continue reported `VMU: checkpoint for Levels/02_SandCanyon.wld, difficulty 1` and re-entered the level. Hatshepsut's completion belongs to the first session. This segment resumes campaign progress using the game's checkpoint, with Sand Canyon restarted from its opening. The resumed logs are in `work/flycast-runs/makeover-full-campaign-resume-16`.

Controller input repeated the trap clear, crossed the first tomb doors that had blocked the first session, and approached the second gallery door from the side that triggered it in the earlier route. Sand Canyon sent the native Tomb of Ramses level change at resumed VBlank 83060. No crash or ZIP error was logged on the resumed Sand Canyon leg. This does not resolve the separate retail bug.

The resumed run entered Tomb of Ramses at VBlank 87744 and began its controller tape at VBlank 88057. The 15-minute checks remain active.

## Tomb of Ramses completed

The stock 16 MiB campaign resumed on the same makeover CDI from the Tomb VMU checkpoint. Live controller inputs crossed the upper ledge and recovered twice around the bridge. The game logged `transition world: Levels/04_ValleyOfTheKings.wld` at VBlank 57328 and `campaign-world 63209 Levels/04_ValleyOfTheKings.wld`. There was no guest fatal or ZIP error on the completed Tomb leg. The minimum sampled Tomb gameplay growth room was 2,032 KiB, using the stock allocator ceiling `0x8cff0000`. This run outlasted the prior host exits while checked live. The cause of those exits remains open.

Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-011645/bench.txt` and `work/makeover-campaign-tomb-{ledge,bridge,high-bridge}.log`.

## Valley opening and Highlander clear

After the host exited in Valley, the same disc resumed from Valley's own VMU checkpoint. The live route cleared the opening, picked up the authored rocket launcher and 25 rockets, defeated the Highlander with Colts, and passed the resulting open tomb gate. The run reached the Gold Ankh room. Sampled heap growth room reached **824 KiB** at VBlank 56204 before the boss fight. No guest fatal, allocation failure, or ZIP error was recorded through this point. Valley has no completed exit yet.

Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-015053/bench.txt` and `work/makeover-campaign-valley-launcher-highlander.log`.

The same Valley session used both original switches from within the game’s two-meter use range, collected the Gold Ankh (`keys=4`), and passed the door that consumed it. The controller then recovered from two blocked hallway approaches and reached the lower hall near `(4.37, -119.49, -565.57)`. The exit remains pending. Controller evidence: `work/makeover-campaign-valley-left-switch.log` and `work/makeover-campaign-valley-lower-combat.log`.

Valley’s heart ambush ran through its full counted enemy wave and opened the authored door. The controller activated the Amon switch via its brush relay from 1.83 m away, then dived to collect the Stone Ankh (`keys=2`). The latest observed gameplay minimum was **340 KiB** growth room in the Amon corridor. No guest fault was logged through the pickup. Evidence: `work/makeover-campaign-valley-heart-trap.log`, `work/makeover-campaign-valley-amon-close.log`, and `work/makeover-campaign-valley-stone-dive.log`.

## Valley east-bank weapon-cycle OOM

- **Build:** `SSTFEDC_16MB_Hatshepsut_Makeover.cdi`, SHA-256 `e7a941d13b6575b92afa41b67e1cc4bf556240dad4283bd90029f77d88c6558e`, stock 16 MiB Flycast, Normal with `please god`.
- **Reproduction:** After the Stone Ankh and final Marsh Hopper/Kleer fight, follow the authored portal to the east river bank. From Colts with the rocket launcher owned, tap D-pad Up to cycle weapons. The second logged next-weapon command, input 3277, stopped the guest before a rocket was fired. Cycling was expected to equip the next owned weapon.
- **Failure:** `new of 131 KB (134568 bytes) by 8c04ccc0`. The page-rounded request would move the heap break from `0x8cfd4000` to `0x8cff5000`, **20 KiB above** the stock `0x8cff0000` ceiling. Immediately before the failure, sampled growth room was **112 KiB** and the preceding periodic status showed **98 KiB** free inside the heap.
- **Allocation:** The exact ELF puts the allocation call at `0x8c04ccbc` with return PC `0x8c04ccc0`. The linker shares this routine among several 8-byte array element types. A scan of all model archives in the verified disc found one matching frame block: `1_00c.gro/Models/Weapons/SingleShotgun/SingleShotgun.mdl`, AV17, 189 vertices × 89 frames × 8 bytes = 134,568 bytes. The failure occurred during the normal Single Shotgun equip on the way to the launcher.
- **Status:** Confirmed guest allocation failure. Valley's exit remains uncompleted. The first retest will compare the existing per-level weapon-cache pressure option and the shorter previous-weapon route to the owned launcher. No new CDI.
- **Evidence:** `work/flycast-runs/makeover-full-campaign-resume-16-20261206-015053/{bench.txt,guest-ring.txt}`, `work/makeover-campaign-valley-pendulum.log`, and `work/makeover-valley-allocation-model.log`. The exact build ELF is `work/karnak-werebull-build-v2/serioussam.elf`.

## Valley east-bank weapon-cache pressure retest

At the same river bank observably reached through the authored teleporter, the normal D-pad Up input changed dual Colts (weapon 3) to the Single Shotgun (weapon 4). The new weapon remained equipped after a three-second wait, and Flycast continued to run. Sampled growth room to the stock allocator ceiling held at **308 KiB** before the input, on switching, and after the wait (VBlanks 51947, 51979 and 52027). The periodic heap report showed **426 KiB free inside the heap** after the switch. The previous pressure-off failure had 112 KiB of growth room and 98 KiB free inside the heap. The combat routes and inventory differed slightly, so this comparison is a repeated failure action with supporting allocator evidence, not a fixed replay or isolated memory-savings measurement.

This used the **same CDI** and switched on only `dc_bLevelWeaponCachePressure` in the verified 16 MiB process before the lower Valley route. The guest logged 11 observed weapon-stock sweeps through the shotgun result. The largest release was **759,296 B (742 KiB)**. Summing sweeps can count the same reloaded assets more than once. The source change enables the existing option in Valley's `DCLEVELS.TXT` entry only, retaining `flatshadows`. Commit `5f61896`. A run from a disc built with that setting and a retail console retest are pending. Valley's actual exit has not been counted. No CDI built.

Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-032009/{bench.txt,guest-ring.txt}`, `work/makeover-campaign-valley-pressure-option.log`, and `work/makeover-campaign-valley-pressure-final-fight.log`.

## Valley completed through the normal Oasis exit

The pressure-on 16 MiB run kept the same makeover CDI. Normal controller inputs reached and crossed the collapsing bridge far enough to trigger the authored sequence. The engine logged `transition world: Levels/06_Oasis.wld` at VBlank **248220**, then `campaign-world 251867 Levels/06_Oasis.wld`. The player reached Oasis gameplay with 200 health, the same 191 weapon ownership mask, and the Tommy Gun equipped. No guest allocation failure or ZIP error was logged through the transition. Valley's lowest sampled growth room was **228 KiB** at renderer frame **52767**, while cycling onward to the rocket launcher on the east bank. Oasis started with the same high-water mark and about 4,396 KiB free inside its heap.

The normal route leads directly to Oasis. The optional secret route to Moon Mountains did not pass: the first shot released the rock but the controller missed the timing to board, and direct fire at the exposed platform produced less than 7 degrees of swing. Gameplay remained live. Moon Mountains remains pending and is not included in the completed-level count. A copy of the Valley VMU checkpoint was saved in `work/makeover-valley-checkpoint-before-bridge` for a separate attempt. The main run continues from Oasis without restarting either level.

Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-032009/{bench.txt,guest-ring.txt,campaign-observer.txt}`, `work/makeover-campaign-valley-authored-bridge.log`, and `work/makeover-campaign-oasis-opening.log`.

## Oasis completed through the native Dunes exit

The same stock 16 MiB run continued from the waterfall landing, then cleared the inner gate and fought through the last arena. The engine logged `transition world: Levels/07_Dunes.wld` at VBlank **302712**. Dunes reached gameplay and accepted ordinary controller inputs. No guest fatal, ZIP error, or allocation failure was recorded on the Oasis leg.

Oasis stayed at **228 KiB** of growth room below the stock allocator ceiling throughout the sampled level. This reflected the high-water mark inherited from Valley, not new growth. The last Oasis periodic heap reports showed about **3,361 KiB** free inside the heap before the ending sequence. Moon Mountains remains pending as a separate native Valley exit branch. No new CDI.

Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-032009/{bench.txt,guest-ring.txt,campaign-observer.txt}`, `work/makeover-campaign-oasis-inner-gate.log`, `work/makeover-campaign-oasis-last-overhead-hopper.log`, and `work/makeover-campaign-dunes-opening.log`.

## Dunes full-health progression stall

On the same stock 16 MiB makeover CDI, the Normal campaign reached the closed final-yard gate. The required Super Health remained on the ground at `(0, 0, -93)` as entity 4527 while the carried player was at 200 health under `please god`. The original template is entity 251. Its pickup calls trigger 161 to start the counted Kamikaze waves. `EntitiesMP/HealthItem.es` only sends the pickup event when `ReceiveItem` succeeds. `EntitiesMP/Player.es` returns success for health only when the rounded health value increases. This is a progression condition in the game's pickup logic, observed here with the test's invulnerability setting. The process and guest stayed live.

For the retest, turn off the already enabled `please god` only long enough to fire one rocket into the ground with no active enemy nearby, then turn it back on. The shot left **183 HP**. Walking into the same pickup restored **200 HP** and immediately released the next live Kamikaze and Walker wave. The guest recorded `god: OFF` followed by `god: ON`. No source or disc change was needed. The run had **228 KiB** of sampled growth room and about **5.2 MiB** free inside the heap around the encounter. The Dunes exit remains pending at this checkpoint.

Evidence: `work/makeover-campaign-dunes-full-health-pickup.log`, `work/makeover-campaign-dunes-kamikaze-wave.log`, and `work/flycast-runs/makeover-full-campaign-resume-16-20261206-032009/{bench.txt,guest-ring.txt}`.

## Dunes completed through the native Suburbs exit

After collecting the Super Health, the run cleared the counted Kamikaze and Walker waves. The earned ammo pack at `(4.5, 0, -124)` spawned the next encounter. The controller cleared that fight, which opened the final-yard door at `z=-208`. The game logged the native transition to `Levels/08_Suburbs.wld` at VBlank **385048** and loaded Suburbs at VBlank **387683**. Dunes retained **228 KiB** of sampled growth room against the stock ceiling throughout the leg. No guest crash, ZIP error, or allocation failure on this route. Same CDI, with no new build.

Evidence: the active run's `bench.txt` and `guest-ring.txt`, and `work/makeover-campaign-dunes-{kamikaze-wave,normal-final-fight,final-yard,native-exit}.log`.

## Suburbs completed through the native Sewers exit

The stock 16 MiB campaign on the same makeover CDI opened both courtyard doors with normal Use inputs. It navigated the plaza and used the east and west statue switches at their original positions. The run then dropped into the sewer shaft and hit the native exit. The engine logged `transition world: Levels/09_Sewers.wld` at VBlank **429240**, then `campaign-world 431824 Levels/09_Sewers.wld`. Sewers reached gameplay and accepted movement. Suburbs held **228 KiB** of growth room below the stock allocator ceiling, reflecting the break inherited from Valley. No guest allocation failure, ZIP error, or crash was logged on the Suburbs leg.

Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-032009/{bench.txt,guest-ring.txt,campaign-observer.txt}` and `work/makeover-campaign-suburbs-{courtyard-doors,east-statue-switch,west-statue-ray,sewer-shaft}.log`. The secret Moon Mountains branch is still pending.

## Sewers VMU recovery after a host exit

Flycast exited while idle in the first pool around 5:52:37 a.m. Eastern on December 6. The guest was still drawing and reported no fatal error. The same stock 16 MiB disc resumed from the native Sewers VMU on Normal, with moving gameplay confirmed. Earlier native level exits remain recorded. The Sewers switch and subsequent route are being replayed from the level start. [Host exit report](https://github.com/sg2anubis/SeriousSamClassic/blob/95c9e9e7a98c39cf33a1a563f59cb8ca407704e9/SamTFE/Sources/dreamcast/benchmarks/flycast-unexpected-process-exit.md#sewers-recurrence-and-checkpoint-recovery).

## Sewers completed through the native Metropolis exit

The same stock 16 MiB makeover CDI resumed on Normal at the Sewers VMU checkpoint. The controller replayed the first pool switch, crossed the upper door, cleared the Reptiloid gate and swam through the last canal. Ordinary jump and forward input took the final ramp. The exact guest event was `event 2001 119936 SSDC: transition world: Levels/10_Metropolis.wld`. No guest crash, ZIP error, or allocation failure occurred on the resumed Sewers leg.

The highest sampled gameplay break was `0x8ca33000` in the final pool, including an observer sample at renderer frame 21593 near `(-185.54, -39.24, -216.10)`. That leaves **5,876 KiB** of growth room below the stock allocator ceiling at `0x8cff0000`. The earlier Sewers entry inherited **228 KiB** of growth room before the Flycast host process exited. This completion demonstrates the resumed route only. It does not validate an uninterrupted Suburbs-to-Metropolis session.

Metropolis loaded at VBlank **124229** and reached playable renderer frame **31680** at its native Sewers entrance. The controller verified movement through the opening fight and onto the first ramp on the same Flycast process.

Evidence is in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-055508/{bench.txt,campaign-observer.txt}` and `work/{makeover-sewers-standard-swim,makeover-sewers-climb-east,makeover-metropolis-native-opening}.log`.

## Metropolis alley performance issue on the stock-memory route

The same stock 16 MiB makeover CDI reached Metropolis through the native Sewers exit. The player cleared the first arena, collected all four scarabs, and crossed the scarab gate into the alley. On Normal with the existing campaign god-mode setting, the controller followed the alley from approximately `(500.35, 0.00, 4.30)` and paused to fight on normal controller inputs. In the crowded bend around `(547.62, 0.00, -30.83)`, several Kleers surrounded the player. Logs fell from approximately **8.7–11.7 FPS** in the preceding stretch to **1.2 FPS at 30–32% game speed** on repeated ten-second status samples near the bend. A usable controller response and steady game speed are expected. Frames and input acknowledgements continued at the slower rate. No guest fault, ZIP error, or allocation failure was logged in this window.

At VBlank **247948**, the game logged 1.2 FPS and 31% game speed. The sampled break at VBlank 247980 was `0x8cd7c000`, leaving **2,512 KiB** below the stock allocator ceiling `0x8cff0000`. The on-screen RAM status used the physical end address and showed 2,576 KiB. The slowdown was observed once on this route. Cause, matched replay, retail verification, and any fix are pending. The campaign continued on the same CDI. With ordinary combat and movement the player reached `(646.59, 0.01, -57.03)` beyond the bend. The subsequent status samples recovered to **8.5–11.5 FPS at 100–103% game speed** with **2,492 KiB** of stock allocator growth room. This was recovery within the same playthrough.

The subsequent native VMU replay revisited the bend at approximately `(549.00, 0.00, -31.68)` with fewer enemies close to the player in the live samples. Its nearest status samples at VBlanks 369540–371336 reported **8.1–10.5 FPS and 99–101% game speed**. As more Kleers crowded the player near `(552.55, 1.57, -36.20)`, the replay reproduced the severe slowdown at **1.5–1.6 FPS and 38–42% game speed**. The sampled break was `0x8cd7d000` (**2,508 KiB** of stock allocator growth room). The report at VBlank 374928 measured **551.9 ms game, 96.6 ms draw and 16.6 ms swap per frame**, about **83% game time**. No guest error was logged. The two observations were on the same route with different enemy timing. A function-level profile is still pending.

On that replay the controller switched to the carried Rocket Launcher and spent nine rockets clearing the group at the bend. The player moved past `(574.17, 0.01, -62.66)`, and nearby status samples recovered to **8.1–11.4 FPS** at full game speed. Loading and using the weapon lowered stock growth room to **2,348 KiB**. The adjustment was to the test route and weapon choice. Evidence is in `work/makeover-metropolis-clustered-kleer-recovery.log` and the same run’s guest logs.

Evidence is in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-055508/{bench.txt,campaign-observer.txt,verified-positions.txt}` and `work/makeover-metropolis-bull-pit.log`.

## Metropolis spike pit and native Continue recovery

On the same stock 16 MiB makeover CDI and Flycast process, normal inputs activated the before-spikes touch field, moved the bull-triggered platform, and crossed to `(683.72, 0.01, -33.97)` at renderer frame **62365**. The player collected the native Minigun and reached the next alley. Later bull knockback sent the player into the pit at about `(677.49, -14.04, -28.50)`. The player remained alive with the campaign’s god-mode setting enabled. Ordinary jump and forward inputs moved inside the pit but did not get over its walls. The game continued rendering. Turning off god mode allowed the normal spikes to kill the player. A native exit from Metropolis was not reached.

I preserved the current 131,072-byte VMU image, used Stop Game and the native Single Player → Continue entry, and resumed Metropolis on Normal in the **same Flycast process**. The guest read `Levels/10_Metropolis.wld` from VMU at VBlank **298232** and finished starting the session at VBlank **302508**. The player returned to the normal map start and controller movement resumed at renderer frame **71027**, with god mode restored. The sampled break remained `0x8cdc0000`, leaving **2,240 KiB** of growth room below the stock ceiling. There was no new guest crash or allocation failure during this reload. This was a Metropolis emulator retry. The separate Karnak retail Stop Game and VMU FPS case remains open.

A second bridge attempt stepped out before the deck reached the near bank. The normal spike death and same-process Continue were repeated. The VMU read Metropolis at VBlank **400544**, and the session finished starting at VBlank **404828**. Movement resumed with **2,264 KiB** of stock allocator growth room at load completion. The live bridge deck spans from 0.5 m west of its origin to 15.5 m east, so the next controller waits for the measured deck edge before jumping. This corrects the test route. No game code or disc contents changed.

Evidence is in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-055508/{bench.txt,campaign-observer.txt,guest-ring.txt}` and `work/makeover-metropolis-{regroup-bridge,after-bridge,spike-pit-recovery,spike-pit-native-retry,native-menu-continue,native-continue-replay}.log`.

### Metropolis side-lane bridge crossing

On the same stock 16 MiB makeover CDI, the controller approached the bridge from the side of the charging Werebull's path. The native platform moved from x 677.5 toward x 664.5. The player jumped from `(663.61, 0.00, -35.98)` at renderer frame **30882** and reached the far bank `(684.49, 0.01, -35.07)` at frame **30916**. The next heap sample at VBlank 166560 was `0x8cdaf000`, **2,308 KiB** below the stock allocator ceiling.

The test controller then waited to hand off to its next route. During the wait the player was knocked back into the pit and a native level exit was still pending. Native Continue read the Metropolis VMU checkpoint on Normal at VBlank **170292** and resumed gameplay at **175016** in the same Flycast process. The next route keeps forward movement active after crossing and skips the backward pickup route once the player reaches x 699. This is a test controller change, with its far-bank retest pending. No game source or CDI changed.

Evidence: `work/makeover-metropolis-seventh-native-stages.log`, `work/makeover-metropolis-eighth-retry.log`, and `work/flycast-runs/makeover-full-campaign-resume-16-20261206-094315/bench.txt`.

### Crowded alley slowdown farther along the same route

On the same stock 16 MiB CDI and Flycast process, another native Metropolis VMU replay reached approximately `(574.5, 0.0, -62.8)`. A group of Kleers blocked the next waypoint while the player had the Rocket Launcher equipped. The guest reported **1.2 FPS at 30% game speed** at VBlank **322764**, with gameplay frames and controller acknowledgements still advancing. The sampled heap break was `0x8cdbb000`, **2,260 KiB** below the stock ceiling. No guest fault or failed allocation was logged. The slowdown can recur farther down the same alley, including with the Rocket Launcher already equipped. This is another route observation with different enemy timing. No function-level profile or game code change was made.

Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-094315/bench.txt` and `work/makeover-metropolis-ninth-stages.log`.
