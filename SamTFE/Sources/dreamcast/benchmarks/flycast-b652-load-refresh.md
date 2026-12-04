# b652 loading-screen redraw throttle on stock Flycast

The Dreamcast-only `loadrefresh500` option raises the normal loading redraw interval from 200 to 500 ms. It is off by default. The first and final callbacks for each progress stage still draw immediately. Both maps drew the same 23 forced updates in both arms.

One b652-derived diagnostic CDI and the same stock 16 MiB Flycast configuration were used for all arms. The Lua harness chose the interval immediately before the menu requested the level. A guest timer bracketed each successful drawport lock through the resulting redraw and buffer swap. The table subtracts the accumulated counters at request from the counters at the first rendered world frame. Request-to-frame time uses nominal 60 Hz guest VBlanks and includes the initial rendered scene or camera. It excludes waiting for the opening briefing or for the player to take control. An initial and a repeated load pair agreed on the request and first-frame markers. The four runs used Flycast fast disc mode.

| Level | Interval | Redraws | Forced | Redraw time | Request to session loaded | Request to first rendered world frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Hatshepsut | 200 ms | 211 | 23 | 9,002.151 ms | 74.417 s | 78.317 s |
| Hatshepsut | 500 ms | 111 | 23 | 7,899.557 ms | 73.883 s | 77.800 s |
| Karnak | 200 ms | 374 | 23 | 10,351.464 ms | 154.950 s | 158.150 s |
| Karnak | 500 ms | 182 | 23 | 8,224.640 ms | 153.617 s | 156.833 s |

The first world frame arrived **0.517 s sooner in Hatshepsut** and **1.317 s sooner in Karnak**. Redraw counts fell by 47% and 51%. Redraws took about 11.5% and 6.5% of the baseline first-frame load times, respectively. Halo's published workload was much more redraw-bound. The saved redraw time and the change in whole-load wall time are separate measurements. Neither is a real-console timing. [Halo loading-screen measurements](https://github.com/JiltedValkyrie/dc-forerunner/blob/d6d6e0cb6cc4525798e8b27429c2687ee8dd4288/docs/LOADING.md)

Diagnostic disc SHA-256 `76639ad5ab611a90ca76a24f18292c4e68599e6a10875ccc595c467670fc8d57`.
