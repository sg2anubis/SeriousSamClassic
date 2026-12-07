# Dreamcast post-fix Metropolis profile and Pyramid opening comparison

Both tests ran on stock 16 MiB Flycast using the same Makeover profiling ELF (SHA-256 `11cdb21f883487fb87ae02fb6849b63656db9acf7b23a0e1ae2fffcc386c57e5`), Reios and a single rendering thread. The tested `clipsectorbox` switch remains opt-in.

## Metropolis bend after sector rejection

The exact bend save from the previous A/B resumed with `clipsectorbox`, `profile` and `profilephases` active. Test input stayed neutral while enemies continued to move. Across five complete ten-second windows, 288 frames averaged 175.0 ms, including **84.2 ms game logic**, **79.3 ms draw** and **11.6 ms PowerVR swap**. A second pass from the same save retained the sampling profiler and disabled phase instrumentation to check how much of the exclusive sample table was driven by instrumentation itself.

| Game phase | ms/frame | Draw phase | ms/frame |
| --- | ---: | --- | ---: |
| Movers | 74.17 | Models | 36.48 |
| TryMove | 61.24 | Visibility | 17.33 |
| Collision | 51.78 | Scan edges | 9.30 |
| Brush collision | 45.08 | Shadows | 8.15 |
| Events | 13.10 | Model lighting | 7.71 |
| Ray casts | 9.25 | Particles | 5.64 |
| Timers | 7.54 | HUD | 3.47 |

The phase measurements are inclusive and overlap. For example, movement contains TryMove and collision, and model lighting is part of model rendering. GLdc indexed draws accounted for 14.39 ms/frame inside the model phase. Movement and brush collision remain the largest timed gameplay costs. Model drawing was the largest measured drawing phase.

### Exclusive samples

These are the running game-thread samples from the three instrumented windows and four sampling-only windows. Percentages use all running samples as the denominator. Entries were assigned to game logic or draw only when the sampled function, inline context or recorded caller supported the assignment. Each window reports a limited number of hot addresses. Shared timer, IRQ and math routines therefore remain partly unassigned, and these lists cover a subset of the profile. Assembly labels are included when just that leaf was named.

| Rank | Game logic function | % | Draw function | % |
| --- | --- | ---: | --- | ---: |
| 1 | `L_store_long_loop` | 0.40 | `generateElementsFastPath` | 2.49 |
| 2 | `L_store_byte_loop` | 0.38 | `packColour` | 1.88 |
| 3 | `CProfileForm::StopTimer_internal(long)` | 0.35 | `memcpy_fast` | 1.68 |
| 4 | `L_cleanup_loop` | 0.27 | `CModelObject::RenderModel_View(CRenderModel&)` | 1.05 |
| 5 | `CRLEBBCompressor::Unpack(void const*, long, void*, long&)` | 0.15 | `FilterBitmap(long, unsigned long*, unsigned long*, long, long, long, long)` | 0.94 |
| 6 | `CTimerValue::operator-=(CTimerValue const&)` | 0.15 | `twid_compute_index` | 0.74 |
| 7 | `CListHead::Head() const` | 0.14 | `copysignf` | 0.56 |
| 8 | `CCastRay::TestBrushSector(CBrushSector*)` | 0.13 | `L_cleanup_loop` | 0.48 |
| 9 | `memcpy` | 0.11 | `timer_getticks` | 0.35 |
| 10 | `L_ready` | 0.09 | `memcpy` | 0.33 |
| 11 | `CTimerValue::operator+=(CTimerValue const&)` | 0.07 | `ReadTSC_profile() [clone .lto_priv.0]` | 0.30 |
| 12 | `CClipMove::ClipMoveToBrushes()` | 0.06 | `L_store_long_loop` | 0.29 |
| 13 | `L_al4both_loop` | 0.06 | `.exit` | 0.28 |
| 14 | `timer_us_gettime64` | 0.06 | `is_header` | 0.27 |
| 15 | `CDynamicContainer<CBrushVertex>::GetIndex(CBrushVertex*)` | 0.06 | `packSubmission` | 0.27 |

The largest unassigned leaves were IRQ restore (5.56%), timer ticks (5.50%), IRQ scoped cleanup (4.65%), `clock_gettime` (4.25%), `ReadTSC_profile` (3.22%), nanosecond timer reads (2.77%) and software square root (2.04%). Phase timing is more informative than this truncated exclusive list for ranking engine gameplay subsystems.

## Great Pyramid opening Kleers

The native wave was triggered after clearing the first active Kleer. The matched checkpoint was near (0.08, 0.01, −223.00), with nine active Kleers within 75 m and close to floor height. This recreated an opening pileup at the doorway with a smaller starting crowd than the earlier report of up to 20 nearby enemies. Off, on and repeated-off each restored the same save and ran a neutral controller for 360 simulation ticks. Phase instrumentation and the sampling profiler were disabled for FPS measurement. The player ended at the same position with the same health in all three arms.

| Switch | Frames | FPS | Game speed | Game logic ms/frame | Draw ms/frame | Minimum heap growth room |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Off | 89 | 2.49 | 50.3% | 512.1 | 63.0 | 1,740 KiB |
| On | 96 | 3.38 | 63.5% | 389.6 | 62.7 | 1,740 KiB |
| Off repeat | 89 | 2.49 | 50.3% | 512.1 | 63.0 | 1,740 KiB |

The switch improved frame rate by 36% and game speed by 13.2 percentage points at this checkpoint. Both arms still ran below full speed. The FPS and game speed cover the entire tick window. Logic and draw times are approximate means from complete timing windows. This capture did not reproduce the older 867 ms/frame figure.
