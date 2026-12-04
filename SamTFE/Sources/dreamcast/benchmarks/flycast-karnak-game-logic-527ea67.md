# Karnak game-logic profile on stock 16 MiB

The control build came from `cccecb1`, which merged the inclusive profiler
from `dreamcast-profiler` at `527ea67`. Flycast used stock 16 MiB, the
campaign RAM recipe, Normal difficulty, and `profile`, `brushstrips`, and
`directbrushes` enabled. It replayed the previous Karnak fight tape with
`please god` and `please giveall`. Both builds used the same VQ/PAL8 trial
archive from the direct-brush benchmark.

## Fight window

The 30-second report ending at VBlank 36,040 covers VBlanks 34,244–36,040,
with the fight tape starting at 32,412 and ending at 36,365. The profiler
reported 3,803 samples and 73% running. The highest observed heap break
in that window was `0x8cf3d000`, 716 KiB below the stock ceiling of
`0x8cff0000`. The control disc SHA-256 was
`cf4ba8831097fb8169d93c4d4cbcf3388b713082103b7027a38137343171e181`.
Reports used the CLI in `profile_report.py` with the build's SH-4
`addr2line`. Some versions of that tool return undecoded Itanium symbols
without their leading underscore. For the tables below those names were
demangled with the matching SH-4 `c++filt` before the report classified them.

### Inclusive breakdown from profile_report.py

| Area | Share of running samples |
| --- | ---: |
| Game tick | 0.0% |
| Entity thinking / AI timers | 0.0% |
| Entity events | 30.2% |
| Movement and physics | 18.7% |
| Collision | 0.0% |
| Rendering the view | 27.0% |
| Models | 19.9% |
| Particles | 19.4% |
| Lighting and shadows | 0.0% |
| GLdc | 22.0% |
| Sound | 0.0% |
| Disc and files | 0.0% |

The inclusive stack scan can pick up stale addresses, and the area report
uses the highest qualifying function for each area. Shares can overlap.
Zero means no qualifying inclusive entry reached the report. The
exclusive samples below show real collision work even though the
inclusive collision row is zero. In particular, the reported 100% for
`UpdateInputBuffers` and 93.8% for `Vector::Length` are unsafe as
estimates of wall-clock cost.

### Top 15 inclusive functions

| Rank | Function | Share of running samples |
| ---: | --- | ---: |
| 1 | `CClientInterface::UpdateInputBuffers` | 100.0% |
| 2 | `Vector<float, 3>::Length` | 93.8% |
| 3 | `spinlock_unlock` | 78.6% |
| 4 | `CCommunicationInterface::Server_Update` | 72.3% |
| 5 | `CWorldBase_OnWorldRender` | 60.9% |
| 6 | `timer_us_gettime64` | 59.2% |
| 7 | `ReadTSC` | 57.0% |
| 8 | `sqrt` | 56.6% |
| 9 | `clock_gettime` | 44.4% |
| 10 | `AllocMemory` | 44.3% |
| 11 | `CListNode::IsTailMarker` | 42.1% |
| 12 | `cosf` | 38.7% |
| 13 | `Vector<float, 3>::operator*(Matrix<float, 3, 3> const&)` | 35.9% |
| 14 | `__movstrSI12_i4` | 34.5% |
| 15 | `CDrawPort::CDrawPort(CDrawPort*, long)` | 34.3% |

### Top 15 exclusive functions

These are the top running PCs from the report. The denominator is all
3,803 samples, including waits. The return-site column comes from the
sampled SH-4 PR register, which can retain a previous call site inside
non-leaf functions. The profiler cannot reconstruct a reliable complete
dynamic call chain from these records.

| Rank | Function | Area | All samples | Most common sampled return site |
| ---: | --- | --- | ---: | --- |
| 1 | `irq_restore` | Platform | 4.2% | `mutex_unlock_common` |
| 2 | `_ieee754_sqrt` | Math | 2.9% | `sqrt` |
| 3 | `CClipMove::ClipToNonZoningSector` | Collision | 1.6% | `CClipMove::ClipMoveToBrushes` |
| 4 | `generateElementsFastPath` | GLdc | 1.6% | — |
| 5 | `AABBox<float, 3>::HasContactWith` | Bounds / collision | 1.3% | `CClipMove::ClipMoveToBrushes` |
| 6 | `glPackHalfFloat` | GLdc | 1.0% | `generateElementsFastPath` |
| 7 | `memcpy_fast` | GLdc | 1.0% | `generateElementsFastPath` |
| 8 | `packColour` | GLdc | 0.9% | `packSubmission` |
| 9 | `glPackNormal` | GLdc | 0.8% | `generate` |
| 10 | `Vector<float, 3>::operator-` | Math | 0.7% | — |
| 11 | `extend_pixel` | Texture processing | 0.7% | `FilterBitmap` |
| 12 | `Vector<float, 3>::operator*(Matrix<float, 3, 3> const&)` | Math | 0.6% | `Vector<float, 3>::operator+=` |
| 13 | `CRenderer::ScanOneLine` | View rendering | 0.6% | `CRenderer::ScanEdges` |
| 14 | `MatrixMulT` | Collision | 0.6% | `Vector<float, 3>::operator-` |
| 15 | `extpix_add` | Texture processing | 0.5% | `FilterBitmap` |

The source-backed collision path is
`CGame::GameMainLoop → CSessionState::ProcessGameTick → HandleMovers →
CMovableEntity::DoMoving → TryToMove → CWorld::ClipMove →
CClipMove::ClipMoveToWorld → ClipMoveToBrushes → ClipToNonZoningSector →
HasContactWith`. The last three stages have corroborating sampled PCs or
return sites. The 2.9% exclusive double-precision square-root row is shared
by multiple callers, so it cannot be attributed to a single collision path.
Other source-backed paths are `CGame::GameMainLoop → ProcessGameTick →
HandleTimers / HandleSentEvents` for entity updates, `CRenderer::Render →
ScanForOtherSectors → ScanEdges → ScanOneLine` for world visibility, and
`glDrawElements → generateElementsFastPath → glPackHalfFloat` for indexed
submission.
The profiler attributed its largest wait chain to
`sem_wait ← irq_inside_int ← cdrom_poll ← syscall_gdrom_check_command`
(18.5% of all samples) and its largest graphics wait chain to
`PVR wait render done ← timer_us_gettime64 ← glFramebufferFinishScene ←
glFinishQueuedScene` (7.3%).

## Bounds trial

`inlinebrushbounds` is a default-off `DCOPTS.TXT` switch. Its only target
is the per-polygon bounds test in non-zoning brush sectors. The trial
spells out all three axes so the compiler can inline the strict comparisons.
Passable polygons are still skipped first. The same polygons reach
narrow-phase collision in the same order, including when a movement box
touches an edge exactly. There is no cache, allocation, change of precision,
or change to AI, damage or collision events.

With this compiler and build the ELF text increased by 44 bytes. The
reported totals for initialized data and BSS were unchanged. A host
comparison of the two predicates matched on one million inputs, including
overlap, exact boundary contact, separation, signed zeros, infinities,
and NaNs.

### Fight comparison from the same save state

Both modes restored the same Flycast save state after input 18 of the
fight tape, kept the same view and held fire for 2,400 VBlanks. The
harness set the option in guest memory immediately after each restore.
This tested the two paths with the same ELF and disc. The disc SHA-256
was `575ccb1ad1dcd726bf7061764a254d950e3407b7ceeae24c8f73b18851192daf`.
Timings are frame-weighted across the three complete reports inside each
40-second run. The reporting intervals span VBlanks 527–2,327 after
restore with the switch off and 530–2,326 with it on.

| Trial | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Min. heap headroom |
| --- | ---: | ---: | ---: | ---: | ---: |
| Off | 8.11 | 57.78 | 52.42 | 16.62 | 716 KiB |
| On | 8.22 | 56.24 | 52.37 | 16.59 | 716 KiB |

The first pair measured 1.54 ms less game time per frame (2.7%). Both
runs reached game sequence 1,208 with 100 player health. The ticks,
player position, and player health matched at all 135 common sampled
sequences. The broad entity hash matched at 76, so the test included a
second control restore to quantify normal variation in that hash.

A separate Flycast session loaded the checkpoint three times, with the
switch off, off again, then on. The first restore from the title screen
followed a different combat path even with the switch off. It measured
6.89 FPS, 80.32 ms of game time and 52.27 ms of draw time. The two
subsequent in-game restores reproduced the table above at the precision
of all three timing reports in each mode.

In the repeated in-game comparison, living-entity health signatures
(entity IDs and raw health values) matched at 129 of 135 common sampled
sequences. At each of the six mismatches the two health signatures matched
again at the next saved sample, within four game sequences. Both ended at
sequence 1,208 with the same health signature and 172 living entities.
Living-entity position signatures matched at 81 of 135 common samples.
The snapshots were taken on VBlank, and the engine records the sequence
number before it finishes processing the tick. These samples therefore
cannot establish exact enemy trajectories or event timing throughout the
fight. The bounds test's decision and traversal order are equivalent by
construction, and the switch remains off by default.
