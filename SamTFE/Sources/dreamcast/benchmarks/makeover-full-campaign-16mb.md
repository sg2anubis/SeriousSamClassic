Warning: a was declared with const; use let for reassignable variables.
# Continuous 16 MiB makeover campaign

One verified retail CDI in Flycast. New Game on Normal with please god. The original executable stays fixed. The tick-lock diagnostics are a separate test.

| Level | Campaign status | Minimum sampled gameplay heap growth room | Peak location |
| --- | --- | ---: | --- |
| Hatshepsut | Completed via real exit | 3,964 KiB | (-21.0, 32.0, -414.8), VBlank 64097 |
| Sand Canyon | Reached, exit pending | 3,988 KiB | (214.5, 0.0, -15.5) |
| Tomb of Ramses | Pending | — | — |
| Valley of the Kings | Pending | — | — |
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
