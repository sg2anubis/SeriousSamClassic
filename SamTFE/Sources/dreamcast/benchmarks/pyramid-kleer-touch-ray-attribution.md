# Great Pyramid opening: event dispatch and ray attribution

## Replay

Stock 16 MiB Flycast with `clipsectorbox`, `clipbrushbox` and `profilephases` enabled. The instrumented ELF was built from the local `d296513` replay with Claude's `334ba10` brush-box changes and the local event/ray probes at `24fc8ad`. Its SHA-256 is `c157983367e58436d388bdc02a38d8d48df031e65bb203d21d38e0037f72e7c4`. The earlier ELF's Flycast save state contains that older executable and its address layout, so the native opening was recreated with the same level assets and Normal settings. The new checkpoint had nine active floor Kleers at about (-0.44, 0.01, -223.00). God mode and ammo supply were route fixtures. No new movement or fire input was applied within the measurement.

The window covered exactly **360 simulation ticks**, **85 rendered frames** and **30.50 emulated seconds** (2.79 FPS, 59.0% game speed). The fixed 48 KiB diagnostic table recorded zero dropped entries. The probe clock reads add overhead. These values identify the hot paths within this run. Events and nested rays overlap, so adding their times would count some work twice.

## Event dispatch

The probe wraps the event queue's actual handler call and records the received event code and entity class. It excludes queue traversal, event creation and cleanup.

| Event | Calls | Calls/frame | Handler ms/frame | Main receiver |
| --- | ---: | ---: | ---: | --- |
| Touch | 22,292 | 262.26 | 87.36 | Kleer, 19,014 calls and 87.32 ms/frame |
| Timer | 2,832 | 33.32 | 20.63 | Kleer, 1,286 calls and 20.47 ms/frame |
| Reconsider behavior | 116 | 1.36 | 1.71 | Kleer |
| Start | 116 | 1.36 | 0.53 | Watcher |
| Sound | 7,199 | 84.69 | 0.12 | Multiple, primarily Trigger by count |
| Watch | 116 | 1.36 | 0.02 | Kleer |
| Pass | 1 | 0.01 | 0.002 | Projectile |
| Damage | 3 | 0.04 | Below 0.001 | Three delivered calls |
| Remaining codes | 66 | 0.78 | Below 0.01 | Mixed |

The other touch receivers were WorldBase (2,655), MovingBrush (539) and Player (84), using about 0.04 ms/frame combined. The next timer receiver by count was Effector (1,349 at 0.10 ms/frame). Kleer uses the engine class name `Boneman`.

## Rays

The probe measures each real `CCastRay::Cast`, labels the enclosing visibility/targeting call, and records the current event only when the origin entity is the event receiver. The dedicated `FireOrHit` label covers the attack eligibility helpers invoked by that state. Unlabeled casts are counted under Other. There is no alternate player in this run, and no cast came through `CheckCloserPlayer`.

| Caller | Casts | Casts/frame | Ray ms/frame |
| --- | ---: | ---: | ---: |
| IsVisible / IsVisibleCheckAll | 9,398 | 110.56 | 40.91 |
| FireOrHit | 1,957 | 23.02 | 14.32 |
| CheckCloserPlayer | 0 | 0 | 0 |
| Other | 359 | 4.22 | 5.13 |
| **Total** | **11,714** | **137.81** | **60.36** |

**8,186 visibility casts started while the same Kleer's touch handler was still on the stack.** That is 87.1% of visibility casts and 69.9% of all casts. They cost **35.66 ms/frame**, already included in the touch-handler and visibility rows. There were **0.43 synchronous visibility casts per Kleer touch** across the sample. Kleers also cast 1,869 FireOrHit and 1,052 visibility rays while handling timers, plus 132 rays while handling reconsider events. The result confirms synchronous touch-to-visibility work. This probe does not resolve which internal state transition each touch took or whether eliminating any particular ray would preserve behavior.

### By Kleer entity ID

Nine Kleers were active at the checkpoint within the floor encounter filter. Twenty Kleer IDs received touches or cast rays across the full window as the encounter continued. Rates use the whole emulated window, including time before a particular entity's first recorded action. The last column includes all rays cast by the individual, including timer-triggered casts.

| ID | Touches | Touches/s | Casts | Casts/touch |
| --- | ---: | ---: | ---: | ---: |
| 3155 | 685 | 22.46 | 25 | 0.04 |
| 3156 | 1,303 | 42.72 | 667 | 0.51 |
| 3165 | 513 | 16.82 | 18 | 0.04 |
| 3166 | 1,227 | 40.23 | 480 | 0.39 |
| 3169 | 1,230 | 40.33 | 839 | 0.68 |
| 3170 | 961 | 31.51 | 903 | 0.94 |
| 3174 | 1,193 | 39.12 | 510 | 0.43 |
| 3175 | 1,121 | 36.75 | 793 | 0.71 |
| 3183 | 888 | 29.11 | 457 | 0.51 |
| 3184 | 1,124 | 36.85 | 736 | 0.65 |
| 3193 | 1,238 | 40.59 | 899 | 0.73 |
| 3194 | 1,580 | 51.80 | 694 | 0.44 |
| 3210 | 1,025 | 33.61 | 680 | 0.66 |
| 3211 | 1,002 | 32.85 | 579 | 0.58 |
| 3221 | 990 | 32.46 | 600 | 0.61 |
| 3222 | 801 | 26.26 | 707 | 0.88 |
| 3239 | 601 | 19.70 | 500 | 0.83 |
| 3240 | 565 | 18.52 | 366 | 0.65 |
| 3252 | 425 | 13.93 | 528 | 1.24 |
| 3253 | 542 | 17.77 | 374 | 0.69 |

No game behavior, default switch, or CDI changed as part of this measurement.
