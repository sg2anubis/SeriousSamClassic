# Metropolis Kleer marker lookups and brush collision

Stock 16 MiB Flycast, Normal, Reios, fast reads on, Makeover data, source `cbaa545` plus Claude's five counter changes and the entity compiler preamble correction. Local test ELF `7b9951a`. The corrected counters are merged only into the [memory branch, 52163d4](https://github.com/sg2anubis/SeriousSamClassic/commit/52163d4331a7f65bfae1ade242b6dda5e4573371). Both `profile` and `profilephases` were enabled. God mode was on. The test began with a copied Metropolis VMU checkpoint and used same-build Flycast state restores after the emulator stopped advancing VBlanks. Latest matched bend capture used an in-game collision bypass to preserve the entrance crowd and restored normal collision before sampling. The faster 8.66 FPS at the bend does not reproduce the historical 1.2 FPS condition.

## Complete sampled intervals

Thirty-second profiles were selected after settling into each recorded location. Frame and phase values use the three consecutive timing reports in that interval. Nested phase timings overlap. Counter rates divide their sums by the timing reports' elapsed game-clock wall time.

| Metric | Alley entrance control | Moderate Kleer crowd at bend |
| --- | ---: | ---: |
| Starts near X, Y, Z | 532.28, 0.00, −15.94 | 552.65, 0.01, −36.48 |
| Kleers within 10 m at capture start | 2 | 4 |
| FPS, full game speed | 7.19 | 8.66 |
| Frame / game / draw / swap ms | 139.02 / 54.99 / 73.70 / 10.33 | 115.41 / 60.51 / 44.13 / 10.70 |
| Profile samples / running | 3,732 / 84% | 3,858 / 82% |
| Timed frames / elapsed | 217 / 30.17 s | 262 / 30.24 s |

| Game phase | Control ms/frame | Bend ms/frame |
| --- | ---: | ---: |
| `timers` | 5.162 | 3.924 |
| `events` | 6.766 | 9.397 |
| `movers` | 47.946 | 55.028 |
| `clip` | 39.775 | 44.297 |
| `try_move` | 43.065 | 46.585 |
| `clip_models` | 1.360 | 1.970 |
| `clip_narrow_model` | 0.143 | 0.291 |
| `grid_find` | 0.515 | 0.507 |
| `ray_cast` | 5.981 | 7.775 |
| `targeting` | 1.579 | 1.669 |

| Counter | Control per second | Bend per second |
| --- | ---: | ---: |
| `passes` | 19.92 | 20.01 |
| `movers` | 151.85 | 136.32 |
| `attempts` | 319.22 | 348.98 |
| `retries` | 44.22 | 78.25 |
| `clips` | 265.16 | 304.50 |
| `events` | 153.91 | 301.72 |
| `touches` | 27.15 | 114.10 |
| `path_lookups` | 17.30 | 57.38 |
| `path_searches` | 0.00 | 0.00 |
| `path_nodes` | 0.00 | 0.00 |
| `marker_scan` | 8704.94 | 26854.21 |

Movement and brush collision were the largest timed game phases at the bend. Marker-scan visits rose 3.1×, path lookups 3.3× and movement touch pairs 4.2×. Neither interval executed an A* search or expanded an A* node. This supports repeated marker scans after motion touches in the moderate crowd. It does not establish how much of the historical 1.2 FPS stall comes from that path, and marker scans were not individually timed. Camera and encounter differed, so the frame-rate change is not an A/B speedup. The crowd remained at four nearby Kleers through the bend capture. The saved state preserves that scene for input-matched comparisons. The test did not read `en_penReference` or rerun with god mode disabled.

## Top sampled PC addresses

Percent of all samples at that address, with the most common caller when recorded. Timer and interrupt functions include profiling costs.

| Rank | Control address and function | Share | Bend address and function | Share |
| ---: | --- | ---: | --- | ---: |
| 1 | `8c1f69da` irq_restore (mutex_unlock_common) | 3.9% | `8c1f69da` irq_restore (mutex_unlock_common) | 4.9% |
| 2 | `8c1f8d2a` _irq_scoped_cleanup (_irq_scoped_cleanup) | 3.2% | `8c1f8d2a` _irq_scoped_cleanup (_irq_scoped_cleanup) | 4.6% |
| 3 | `8c20772c` timer_getticks (timer_ns_gettime) | 2.4% | `8c20772c` timer_getticks (timer_ns_gettime) | 2.7% |
| 4 | `8c03e634` ReadTSC_profile() (ReadTSC_profile()) | 2.0% | `8c03e628` ReadTSC_profile() (CTimerValue::operator-=(CTimerValue const&)) | 2.5% |
| 5 | `8c207dee` timer_ns_gettime (timer_ns_gettime) | 2.0% | `8c2076fc` timer_getticks (timer_ns_gettime) | 2.0% |
| 6 | `8c03e628` ReadTSC_profile() (CTimerValue::operator-=(CTimerValue const&)) | 1.8% | `8c03e634` ReadTSC_profile() (ReadTSC_profile()) | 1.9% |
| 7 | `8c207758` timer_getticks (timer_ns_gettime) | 1.7% | `8c0aadcc` CTimerValue::operator-=(CTimerValue const&) (CTimerValue::operator-=(CTimerValue const&)) | 1.7% |
| 8 | `8c2076fc` timer_getticks (timer_ns_gettime) | 1.6% | `8c207758` timer_getticks (timer_ns_gettime) | 1.6% |
| 9 | `8c1d57ac` memcpy_fast (generateElementsFastPath) | 1.4% | `8c207dee` timer_ns_gettime (timer_ns_gettime) | 1.5% |
| 10 | `8c0aae34` CTimerValue::operator+=(CTimerValue const&) (CTimerValue::operator-=(CTimerValue const&)) | 1.3% | `8c0aae34` CTimerValue::operator+=(CTimerValue const&) (CTimerValue::operator-=(CTimerValue const&)) | 1.4% |
| 11 | `8c1d38b0` packColour (packSubmission) | 1.2% | `8c1f4858` clock_gettime (clock_gettime) | 1.3% |
| 12 | `8c1f481e` clock_gettime (ReadTSC_profile()) | 1.1% | `8c1e68a0` _ieee754_sqrtf (sqrtf) | 1.1% |
| 13 | `8c1e68a0` _ieee754_sqrtf (sqrtf) | 1.0% | `8c207d88` timer_getticks (DCPhaseScope::Stop()) | 1.1% |
| 14 | `8c1f4858` clock_gettime (clock_gettime) | 1.0% | `8c1d57ac` memcpy_fast (generateElementsFastPath) | 1.1% |
| 15 | `8c1d5fe8` generateElementsFastPath (generateElementsFastPath) | 1.0% | `8c1f481e` clock_gettime (ReadTSC_profile()) | 1.1% |

## Top inclusive samples

These are the raw older Makeover runtime's inclusive entries, symbolized with the matching ELF and checked with `profile_report.py`. The unwinder oversamples common return frames and can list a function at multiple addresses. The raw shares are useful for comparison with a future corrected replay but are not additive time attribution. The host-side `d0974ca` symbolizer cannot repair the guest's older stack collection.

| Rank | Control address and function | Raw share | Bend address and function | Raw share |
| ---: | --- | ---: | --- | ---: |
| 1 | `8c1f4858` clock_gettime | 82.8% | `8c1f4858` clock_gettime | 81.0% |
| 2 | `8c03e634` ReadTSC_profile() | 82.7% | `8c03e634` ReadTSC_profile() | 80.9% |
| 3 | `8c0aadcc` CTimerValue::operator-=(CTimerValue const&) | 82.6% | `8c0aadcc` CTimerValue::operator-=(CTimerValue const&) | 80.8% |
| 4 | `8c1e323c` sqrtf | 67.8% | `8c1e323c` sqrtf | 63.9% |
| 5 | `8c1c5718` CClientInterface::UpdateInputBuffers() | 63.4% | `8c1c5718` CClientInterface::UpdateInputBuffers() | 57.9% |
| 6 | `8c1c5708` CClientInterface::UpdateInputBuffers() | 63.1% | `8c1c5708` CClientInterface::UpdateInputBuffers() | 57.8% |
| 7 | `8c091dd0` BSPNode<double, 3>::FindLineMinMax(BSPLine<double, 3>&, Vector<double, 3> const&, Vector<double, 3> const&, double, double) | 61.6% | `8c091dd0` BSPNode<double, 3>::FindLineMinMax(BSPLine<double, 3>&, Vector<double, 3> const&, Vector<double, 3> const&, double, double) | 54.7% |
| 8 | `8c1e590c` _ieee754_atan2f | 55.7% | `8c091ca0` BSPNode<double, 3>::FindLineMinMax(BSPLine<double, 3>&, Vector<double, 3> const&, Vector<double, 3> const&, double, double) | 50.8% |
| 9 | `8c1aadd6` CCastRay::TestBrushSector(CBrushSector*) | 55.2% | `8c07ace2` CNetworkLibrary::TimerLoop() | 41.3% |
| 10 | `8c1aeb6e` CCastRay::Cast(CWorld*) | 48.5% | `8c1fdcf2` mutex_unlock_common | 40.8% |
| 11 | `8c1e34ee` cosf | 46.6% | `8c2216ba` fprintf | 40.6% |
| 12 | `8c0a82e0` CMovableEntity::PreMovingNew() | 45.8% | `8c045fac` CTString::operator+=(CTString const&) | 40.4% |
| 13 | `8c06be2e` CDrawPort::Lock() | 45.1% | `8c1aadd6` CCastRay::TestBrushSector(CBrushSector*) | 39.8% |
| 14 | `8c0b2f54` CPlacement3D::RelativeToAbsolute(CPlacement3D const&) | 43.9% | `8c1e590c` _ieee754_atan2f | 39.2% |
| 15 | `8c07ace2` CNetworkLibrary::TimerLoop() | 37.4% | `8c1fb464` spinlock_unlock | 38.7% |

The original run near (552.55, 1.57, −36.20) logged 1.2 FPS at 31% game speed. The reproduced bend was near ground height and ran at full game speed. An additional lure pass went forward to x≈574 and returned. It brought back three nearby Kleers and did not recreate the larger or elevated jam. The 1–2 FPS profile remains open.

The same-build save state for the 4-Kleer bend is `work/metropolis-kleer-profile-four-kleer-bend.state`. Controller tape and profile windows are under `work/flycast-runs/metropolis-kleer-profile-crowd-resume-16/`. The original control inputs are in `work/flycast-runs/metropolis-kleer-profile-gate-resume-16/bench.txt`. No retail CDI was produced.
