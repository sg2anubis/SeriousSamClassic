# Flycast exits during the 16 MiB campaign

**Status:** Open. The host process disappeared in consecutive campaign sessions. The evidence does not yet establish a Dreamcast game crash or a Windows application fault.

**Build:** The verified `SSTFEDC_16MB_Hatshepsut_Makeover.cdi`, SHA-256 `e7a941d13b6575b92afa41b67e1cc4bf556240dad4283bd90029f77d88c6558e`. Stock 16 MiB Flycast, Normal, continuous campaign or Resume via the VMU.

## Latest interruption

- Last telemetry was December 5 at about 10:29:30 p.m. Eastern, during **Tomb of Ramses**. This was the run resumed from a Tomb VMU checkpoint.
- The last controller action was tape action 54. The log stopped at VBlank 9780, frame 1231. The read-only player sample placed Sam at approximately `(-8.50, -15.99, 81.50)`.
- Last heap break was `0x8cca1000`, leaving **3,388 KiB** below the stock allocator ceiling `0x8cff0000`.
- Expected Flycast to stay open and continue consuming controller inputs. Observed the PID missing at the check. There was no game fatal marker, ZIP error, completed run marker, matching Windows Application error record in the checked window, or launcher exit-code message.
- The prior session also stopped in Tomb of Ramses without a logged game crash. The earlier Sand Canyon process exit is separate from the route stall that preceded it.

## Recovery

The 15-minute check relaunched the same CDI with a copy of the last VMU checkpoint. The interrupted run is preserved in `work/flycast-runs/makeover-full-campaign-resume-16-20261205-222645`. The replacement is `work/flycast-runs/makeover-full-campaign-resume-16-20261205-223146`. No engine change or new CDI was made.

## Further recurrence after the Tomb restart

At 10:43:59 p.m. Eastern on December 5, the replacement run stopped during Tomb controller tape action 645 (VBlank 43877, last sampled frame 13268). The read-only observer last saw Sam at approximately (−23.88, −14.69, 110.69). The latest sampled heap break was `0x8cd2c000`, leaving 2,832 KiB to the 16 MiB allocator ceiling. No game fatal marker, ZIP error, or level exit was logged. The interrupted run is preserved at `work/flycast-runs/makeover-full-campaign-resume-16-20261205-223146`. The automated check relaunched the same CDI from the Tomb VMU checkpoint. The host exit cause is still open.

## Third Tomb interruption

At 10:59:30 p.m. Eastern on December 5, Flycast disappeared during controller tape action 661, at VBlank 44735. The last read-only position was approximately (0.02, −13.80, 113.50), with the latest sampled heap growth room still at 2,832 KiB. The prior interruption occurred at action 645, with a different player position. Again, the guest did not log a fatal error or transition. Logs were retained in `work/flycast-runs/makeover-full-campaign-resume-16-20261205-224702`.

The restart from the Tomb VMU checkpoint now includes a host-only Flycast save-state checkpoint every 30 seconds of active gameplay, when controller input is idle. A later launch can attempt to restore that checkpoint and its input index after verifying the same campaign level. This is a recovery measure while the host exit remains unexplained. No game code or CDI changed.

## Fourth Tomb host exit and failed rolling restore

At 11:08:52 p.m. Eastern on December 5, the emulator disappeared during Tomb tape action 288, at VBlank 23142 after the action returned. The last player sample was near (−19.74, −16.99, 135.50); sampled heap growth room was 3,108 KiB. No game crash, level exit, or ZIP error was logged.

The prior session had captured an emulator state at tape action 259. The replacement session `work/flycast-runs/makeover-full-campaign-resume-16-20261205-231642` copied the matching state and reached Tomb gameplay from the VMU. It then stopped producing frames at VBlank 6704 while its process stayed alive, immediately after the attempt to load slot 9. There was no completed restore marker, normal exit, or guest fault. The test confirms capture, but restoring the rolling state in a fresh process is unsafe in this setup. I disabled automatic state loading, preserved the state and logs, and relaunched the unchanged CDI through the Tomb VMU checkpoint again. Rolling capture remains enabled for an isolated follow-up. The earlier unexplained process exits are still open.

## Live host stall with rolling restore disabled

At about 11:28:12 p.m. Eastern on December 5, the VMU-only retry stopped advancing at Tomb tape action 400, near (−3.17, −16.99, 118.54). The final heap sample was `0x8cd23000`, leaving 2,868 KiB of growth room. The Flycast process still existed, but its CPU time was flat across a three-second observation, and the frame and input logs were stale for more than three minutes. There was no guest fault or normal end marker. The last completed rolling save was at VBlank 28622, about 30 seconds before the freeze, and no state restore was attempted in this run. The logs and state are preserved in `work/flycast-runs/makeover-full-campaign-resume-16-20261205-231936`.

I ended only that verified frozen process and resumed from the Tomb VMU checkpoint on the original CDI. The new host test switches Flycast's threaded renderer off and disables automatic save-state capture and load. Neither the game executable nor the disc changed. The cause is still open. Any stability improvement in this run would need a follow-up comparison with these settings varied individually.

## Host isolation trial still exited

At 11:44:31 p.m. Eastern on December 5, Flycast disappeared again during Tomb tape action 645, despite threaded rendering and automatic save states both being off. The last position was approximately (0.64, −0.46, 45.71), distinct from the previous action-645 exit. The latest sampled heap break was `0x8cd1d000`, leaving 2,892 KiB of growth room. The game recorded neither a fatal error nor a level exit. The launcher did not record a normal exit and stderr was empty. Preserved run: `work/flycast-runs/makeover-full-campaign-resume-16-20261205-233216`.

The VMU retry still uses the same stock-memory CDI. This time Tomb uses live waypoint steering instead of the archived video-frame tape. Other levels' existing tape remains available. No new CDI was made. This comparison will help distinguish problems specific to the archived controller route from the repeated host exits.

## Host exit with live controller input

At 12:00:01 a.m. Eastern on December 6, the Flycast process disappeared during Tomb of Ramses with threaded rendering and automatic save states off. This run used live waypoint controls. The controller had ended earlier when it could not reach the first ramp waypoint at `(-11.5, 85)`. The game continued to produce frames after the controller ended. The last recorded player position was approximately `(-6.49, -16.00, 88.51)` at frame 13,354. The heap break was `0x8cc95000`, leaving **3,436 KiB** below the stock ceiling. There was no guest fatal, ZIP error, or real level exit. Evidence is preserved in `work/flycast-runs/makeover-full-campaign-resume-16-20261205-234709` and `work/makeover-campaign-tomb-adaptive.log`.

The same CDI was relaunched from the Tomb VMU checkpoint. The retry adds two waypoints centered on the approach observed in the earlier completed Tomb run. The process exit remains open and also occurs with the archived controller tape disabled.

## Ramp passed, then a separate stair approach stalled

At 12:16:01 a.m. Eastern on December 6, the same stock 16 MiB run again lost the Flycast process in Tomb of Ramses. The corrected ramp approach had worked. The controller stopped at `(-44.97, 4.00, -80.34)` while targeting `(-55.5, -80.3)`. Flycast continued producing frames for several more minutes, ending at frame 7,713. The last heap break was `0x8cd4f000`, leaving **2,692 KiB** below the stock ceiling. No guest fatal, ZIP error, normal launcher exit, or matching Windows Application error event was found. The host exit remains open. Evidence is in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-000257` and `work/makeover-campaign-tomb-ramp.log`.

The previous successful Tomb route approached the stair from around `(-44.7, -91)` and reached the upper landing at Y ≈ 8 before heading west. The next VMU retry follows that approach. The game code and CDI are unchanged.

## Upper stair passed

At 12:30:01 a.m. Eastern on December 6, the same Flycast process disappeared again in Tomb. The live controller cleared the previously blocked stair using the upper landing, then stopped against the next floor change at `(-79.51, 12.00, -96.50)`. The guest continued updating frames for almost seven minutes after the controller stopped. The final allocator break was `0x8cd42000`, leaving **2,744 KiB** below the stock ceiling. No guest fault, ZIP error, level exit, or normal launcher exit was recorded. Preserved evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-001657` and `work/makeover-campaign-tomb-stair.log`.

The next VMU retry follows the earlier successful route from the west side of this floor change, via `(-88.7, -96.7)` onto the Y ≈ 16 landing. No game code or CDI changed.

## Windows launcher comparison

At 12:45:32 a.m. Eastern on December 6, the host exited again in Tomb, with the controller idle after failing to pass a corner at `(-33.50, 6.00, -75.00)`. The final allocator break was `0x8ccfe000`, leaving **3,080 KiB** below the ceiling. Frames continued for eight minutes after the last controller input. No guest crash, ZIP error, or level exit was recorded. Preserved evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-003144` and `work/makeover-campaign-tomb-upper.log`.

The next retry starts the same checkpoint supervisor through Windows PowerShell's `Start-Process` and records its output separately. This changes how the host process is launched while keeping the same CDI and Flycast settings. Controller waypoints now follow the known floor-level path near `(-29.3, -79)`, which avoids the raised corner where the previous attempts stalled. The host exit remains open.

## Windows launcher trial also exited

At 12:59:32 a.m. Eastern on December 6, Flycast exited again after being started through PowerShell. The corrected controller route reached the Y ≈ 16 landing, then stopped short of the next climb at `(-14.50, 16.00, -104.50)`. The guest continued running for five minutes after the last input. The last heap break was `0x8cd70000`, leaving **2,560 KiB** below the ceiling. No guest fatal, ZIP error, level exit, or launcher exit code was recorded. Logs: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-004655` and `work/makeover-campaign-tomb-turn.log`.

The replacement still uses the same VMU checkpoint and disc. The controller follows the earlier successful path via `(-11.1, -104.32)` and `(-8.66, -106.79)` to the next stair. The host exit remains open.

## First Valley host exit after the real Tomb transition

The continuously observed session cleared Tomb and played Valley of the Kings. At 1:47:03 a.m. Eastern on December 6, Flycast disappeared during Valley tape action 499 with **1,008 KiB** of sampled heap growth room. The last player sample was near `(-50.57, -89.99, 249.50)`, frame 29,057. No guest fault or level exit was logged in Valley. The in-game VMU checkpoint had already advanced to Valley, so the recovery resumed from Valley's opening with the same disc. The next session uses live controller waypoints because the tape had looped around the opening area. Evidence: `work/flycast-runs/makeover-full-campaign-resume-16-20261206-011645`.

The process stayed alive through repeated live checks and past the earlier 13–14 minute exits. On this run it disappeared after roughly ten minutes without a live tool check. That timing is a lead for isolating the host runner, with no confirmed cause yet.

## Live-check comparison

The Valley VMU retry `work/flycast-runs/makeover-full-campaign-resume-16-20261206-015053` stayed alive for over 59 minutes with frequent live checks and ordinary controller input. During that time it cleared the Highlander, Gold Ankh, and lower-hall door sequence. The unchanged disc and emulator passed the durations at which earlier sessions disappeared. This narrows the investigation toward the host session lifecycle. A controlled idle comparison and the actual termination cause are still outstanding.

## Sewers recurrence and checkpoint recovery

On December 6 around **5:52:37 a.m. Eastern**, Flycast PID 468 disappeared while idle at the first Sewers pool. Last position `(-2.49, -20.03, -103.48)`, renderer frame **138515**, and **228 KiB** of growth room below the stock allocator ceiling. The guest had just reported about **5,526 KiB** free inside the heap and continued drawing through the final samples. The last controller input was recorded at about **5:41:10 a.m.**, about 11.5 minutes earlier. There was no guest fault, failed allocation, or final `matrix-end` marker. The captured host stderr was empty. The Windows Application log query returned no matching record, and this run did not preserve a launcher exit code. The host termination cause remains open.

The session had already completed Valley, Oasis, Dunes, and Suburbs via native exits. Its evidence remains under `work/flycast-runs/makeover-full-campaign-resume-16-20261206-032009`. The same CDI relaunched from the native Sewers VMU checkpoint on Normal in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-055508`. This is a level-start recovery. The submerged switch and pool route need to be repeated. No new CDI.

## Metropolis recurrence near the third scarab

On December 6 around 8:38:10 a.m. Eastern, Flycast PID 20196 exited near the third scarab in Metropolis on the same stock 16 MiB makeover CDI. The last recorded position was `(368.50, 0.00, 70.33)`, with 200 health. The controller had last sent input at 8:34:05 a.m. Eastern after failing to reach the third-scarab waypoint. The guest continued drawing for another four minutes. The last status sample showed **10.8 FPS at 100% game speed** and the final heap break was `0x8cdfd000`, **1,996 KiB** below the stock allocator ceiling. Renderer frame **131485** was the last complete benchmark sample. There was no guest fatal, ZIP error, failed allocation, or `matrix-end` marker. Host stderr was empty and the Windows Application log query returned no Flycast crash record. The old launcher did not record the process exit code. The reason for termination remains open.

Evidence is in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-055508` and `work/makeover-metropolis-protected-replay-stages.log`. The same CDI relaunched as PID 1828 in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-084113` and read the Metropolis VMU checkpoint on Normal. The replacement run has a host-side process watcher that records the Windows exit code. No game code or CDI changed.

## Host tooling lifetime comparison

The replacement Metropolis run `work/flycast-runs/makeover-full-campaign-resume-16-20261206-084113` cleared the native opening gate and collected two scarabs before stopping at `(335.66, 0.00, 15.18)` at 8:54:40 a.m. Eastern on December 6. Its final benchmark sample was VBlank **48240**, renderer frame **9437**, break `0x8cc86000` (**3,496 KiB** of stock growth room). The final ordinary controller pulse was acknowledged at VBlank 48272. There was no guest fatal or memory failure. Flycast, its Python controller helpers, and the Windows process watcher were gone by the next check. The watcher log contains its start line only.

A follow-up from the same VMU checkpoint with no opening-route controller started reached VBlank **36000**, renderer frame **5860**, and then stopped producing samples. Its last status was **11.1 FPS at 100% game speed**, with **5,240 KiB** of growth room below `0x8cff0000`. Comparing an idle run at the level start with the previous exit mid-route points to host tooling lifetime. The Node tool also reported an inactivity reset before the next command. A Windows exception code has still not been captured. Both runs used the same CDI, and the replacement resumed from the original level-start VMU checkpoint. Evidence is in `work/flycast-runs/makeover-full-campaign-resume-16-20261206-085638` and the two runs’ `bench.txt` files.
