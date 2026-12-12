# Stock 16 MiB campaign handoff, December 6, 2026

Automated play stopped at the owner’s request. **Eight native level exits were verified. Metropolis was reached and partially played. Its exit remained unverified at handoff.** Flycast was left running in Metropolis, approximately `(-32.8, -8.0, 20.5)` near the opening ramp after the last native Continue. The Metropolis VMU checkpoint was verified. The controller jobs and the 15-minute automation were stopped, and the last input was acknowledged. No new CDI was built and no fixes were started at handoff.

The run used `SSTFEDC_16MB_Hatshepsut_Makeover.cdi` in Flycast with stock 16 MiB, New Game on Normal and `please god`. The CDI SHA-256 was `e7a941d13b6575b92afa41b67e1cc4bf556240dad4283bd90029f77d88c6558e`. VMU Continue recovered progress at the start of a level after host exits or player deaths. In Valley, the finishing replay used the existing level-only weapon-cache pressure setting. This is emulator evidence across checkpoint retries. Retail verification and a single uninterrupted campaign are still open.

## FPS and memory by level

| Level | Native result | Input-active FPS | All playable FPS | Status FPS range | Lowest stock heap growth room |
| --- | --- | ---: | ---: | ---: | --- |
| Hatshepsut | Completed → Sand Canyon | 20.0 | 19.7 | 6.6–39.9 | 3,964 KiB near the last approach, `(-21.0, 32.0, -414.8)` |
| Sand Canyon | Completed → Tomb, after VMU resume | 16.2 | 16.2 | 8.1–24.3 | 3,676 KiB near `(-29.1, -12.5, 90.0)` |
| Tomb of Ramses | Completed → Valley, after VMU resume | 17.4 | 18.0 | 6.0–26.3 | 2,032 KiB on the upper route near `(137.0, 62.0, -333.8)` |
| Valley of the Kings | Completed → Oasis with weapon-cache pressure enabled | 16.7 | 17.0 | 4.2–33.5 | 112 KiB immediately before the pressure-off OOM. 228 KiB on the completed pressure-on replay. |
| Moon Mountains | Optional Valley route was skipped | — | — | — | — |
| Oasis | Completed → Dunes | 21.0 | 20.3 | 5.7–32.5 | 228 KiB inherited from Valley |
| Dunes | Completed → Suburbs | 13.4 | 13.7 | 7.1–21.3 | 228 KiB inherited |
| Suburbs | Completed → Sewers | 9.9 | 10.3 | 4.3–14.4 | 228 KiB inherited |
| Sewers | Completed → Metropolis, after VMU resume | 15.9 | 16.9 | 7.8–26.5 | 228 KiB on original entry. 5,876 KiB in the final pool on the resumed leg that finished. |
| Metropolis | Partial. Scarab gate, alley and timed bridge crossed. Native exit pending. | 11.8 | 12.3 | 1.0–32.8 | 1,660 KiB across attempts, after a same-process retry near the bridge pit |
| Alley of the Sphinxes | Unreached | — | — | — | — |
| Karnak | Unreached in this campaign | — | — | — | — |
| Luxor | Unreached | — | — | — | — |
| Sacred Yards | Unreached | — | — | — | — |
| The Great Pyramid | Unreached | — | — | — | — |

Input-active FPS was **16.7** across the eight completed maps, weighted by observed duration, and **14.5** including the partial Metropolis attempts. The aggregates cover qualifying intervals from 24 run directories. They include repeat attempts and differ from a single-pass average. FPS uses renderer-frame deltas divided by elapsed emulator VBlanks at 60 Hz. Intervals were matched to the same level with the player alive, menus and NETRICSA closed, and frames advancing. Input-active intervals were within eight seconds of an automated input marker, so they can include short gaps between actions. The range uses the guest’s roughly 10-second status samples around those inputs and excludes samples at zero game speed. Values are Flycast measurements.

Heap growth room is the distance from the program break to the usable stock ceiling `0x8cff0000`. The physical end is `0x8d000000`. An inherited break can leave very little room for further growth while several MiB remain free inside the heap.

## Native level-change timings

The duration is from the engine transition event to the next world marker, using emulated VBlanks at 60 Hz. It includes any transition work in that interval and is not a retail optical load measurement.

| Exit | Transition → next world, VBlanks | Seconds |
| --- | --- | ---: |
| Hatshepsut → Sand Canyon | 66624 → 70520 | 64.9 |
| Sand Canyon → Tomb of Ramses | 83060 → 87744 | 78.1 |
| Tomb of Ramses → Valley of the Kings | 57328 → 63209 | 98.0 |
| Valley of the Kings → Oasis | 248220 → 251867 | 60.8 |
| Oasis → Dunes | 302712 → 305444 | 45.5 |
| Dunes → Suburbs | 385048 → 387683 | 43.9 |
| Suburbs → Sewers | 429240 → 431824 | 43.1 |
| Sewers → Metropolis | 119936 → 124229 | 71.6 |

## Failures and retests

- **Valley single-shotgun allocation failure.** Switching from dual Colts to the Single Shotgun near the east-bank teleporter failed with `new of 131 KB (134568 bytes) by 8c04ccc0`. The heap could grow 112 KiB and the preceding status showed 98 KiB free inside it. The page-rounded request projected `0x8cff5000`, 20 KiB beyond the ceiling. Valley’s level-only weapon-cache pressure retest equipped the shotgun with 308 KiB of growth room and 426 KiB free inside the heap. The largest sweep freed 742 KiB. The pressure-on route subsequently completed Valley. The setting is on the memory branch at `5f618964d51bbf48dffba47d71322a54cb8a05db`. Fresh-disc and retail retesting remain pending. [Failure and retest](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#valley-east-bank-weapon-cycle-oom)
- **Metropolis Kleer slowdown.** The lowest input-adjacent status sample was 1.0 FPS at 27% game speed near `(556.1, 1.1, -44.8)`. The crowded bend repeatedly reached 1.2–1.6 FPS. One comparable sample broke down into 551.9 ms game, 96.6 ms draw and 16.6 ms swap. Farther down the alley near `(574.5, 0, -62.8)`, it reproduced at 1.2 FPS and 30% game speed with the Rocket Launcher equipped and 2,260 KiB of growth room. Controller input and frames continued. Clearing the crowd recovered full game speed. The function-level cause and a fix remain open. [Benchmark](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#metropolis-alley-performance-issue-on-the-stock-memory-route)
- **Unexpected Flycast host exits.** The process disappeared during several legs, including an idle Metropolis test. The guest was still drawing before the last sample. The reports show no guest fatal or failed allocation at those exits. On a recurrence the controller and process watcher also disappeared before the watcher could record an exit code. That points to the host test session lifecycle. The exact mechanism is still open. Native VMU Continue recovered each affected checkpoint for which the test resumed. [Host exit report](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/flycast-unexpected-process-exit.md)
- **Dunes progression with full health.** At 200 HP under god mode, the player could not collect the Super Health that starts the final counted wave. Briefly turning god mode off and taking ordinary self-damage lowered health to 183. The pickup then triggered the wave and Dunes completed through its native exit. This was an observed pickup condition during the test, with no game change. [Retest](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#dunes-full-health-progression-stall)
- **Metropolis bridge and controller retries.** Normal input crossed the timed deck more than once, including a side-lane jump to `(684.49, 0.01, -35.07)` with 2,308 KiB of growth room. One earlier attempt collected the Minigun and reached the next corridor. Later Werebull knockbacks and controller timing sent the player back into the pit. The guest continued running. VMU Continue repeatedly restored Metropolis and the carried inventory. No completed Metropolis exit was logged. [Bridge evidence](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#metropolis-side-lane-bridge-crossing)

The earlier **retail Sand Canyon `Sounds/Items/HealthLarge.wav` ZIP screen** and **retail Karnak Stop Game / VMU FPS and weapon-switch cases** are separate hardware observations. This campaign did not reproduce or resolve them. Likewise, the extra Karnak `please giveall` stress route was not reached in this run.

The raw evidence is in `work/flycast-runs/makeover-full-campaign-16` and the corresponding `makeover-full-campaign-resume-16*` directories. The handoff process was PID 21952 under `makeover-full-campaign-resume-16-20261206-114712`. Its last automated pulse was `route-end 1945 101539`. [Full campaign chronology](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md)
