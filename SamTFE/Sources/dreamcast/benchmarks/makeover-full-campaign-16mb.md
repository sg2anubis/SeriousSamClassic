Warning: a was declared with const; use let for reassignable variables.
# Continuous 16 MiB makeover campaign

One verified retail CDI in Flycast. New Game on Normal with please god. The original executable stays fixed. The tick-lock diagnostics are a separate test.

| Level | Campaign status | Minimum sampled gameplay heap growth room | Peak location |
| --- | --- | ---: | --- |
| Hatshepsut | Completed via real exit | 3,964 KiB | (-21.0, 32.0, -414.8), VBlank 64097 |
| Sand Canyon | Completed via real exit after VMU resume | 3,676 KiB | (−29.1, −12.5, 90.0) |
| Tomb of Ramses | Completed via real exit after VMU resume | 2,032 KiB | (135.11, 62.01, −334.44), VBlank 49465 |
| Valley of the Kings | Both Ankhs collected through normal gameplay. Exit pending. | 340 KiB so far | Amon switch corridor at (−69.24, −123.49, −535.17), VBlank 269666 |
| Moon Mountains | Pending | — | — |
| Oasis | Pending | — | — |
| Dunes | Pending | — | — |
| Suburbs | Pending | — | — |
| Sewers | Pending | — | — |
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
