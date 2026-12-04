# Karnak warm-fight phase profile

The stock 16 MiB Flycast run used the inclusive sampling profiler at
`d0974ca`, `profile`, `brushstrips`, `directbrushes`, and
`inlinebrushbounds`. File tracing was disabled. The replay held fire
from the fixed view at the end of input 18 on the Karnak fight tape.
The comparison used the same in-game save state and executable for
both modes. Because a Flycast save state includes the executable, the
trial build recreated the checkpoint with the same controller tape.

The trial CDI SHA-256 was
`afc690b703f6b2366e2523ac8f81a7061746cb554233f9e812f20cad0ead4b08`.
The timing comparison uses complete frame reports inside the first
2,400 VBlanks after each restore. The hold continued to 3,600 VBlanks
so that a full 30-second sampling report could fit after the next
profiler boundary.

`profilephases` enables scoped elapsed-time counters. The drawing
scopes also track the indexed and array GLdc calls made inside each
scope, so their contribution can be subtracted. Phase measurements are
inclusive. For example, lighting can run within model rendering and
collision can run within mover updates. These rows can overlap.

## Trial

The largest exclusive PC was KOS interrupt restoration around
synchronization. Changing that primitive would affect runtime scheduling.
The next actionable hotspot was repeated conversion of default
attributes inside indexed vertex generation. With
`reuseindexeddefaults` enabled, a submission packs the current
secondary texture coordinates and normal once when their corresponding
arrays are disabled. Enabled arrays and all downstream transforms and
clipping still use the existing paths. The converters and rounding are
identical in both modes. The switch is off by default.

A host test compared the original and trial indexed-generation
functions on 1,280 submissions. Both switch positions produced
byte-identical vertices across all array-enable combinations, both
color formats, marked strip ends, and special texture-coordinate
values including signed zero, subnormals, infinity and NaN.

## What the warm view costs

The complete control sample window was VBlanks 36,048–37,844
(3,616 samples, 86% running, zero GD-ROM wait samples). The two
complete frame reports inside that window covered 286 frames.
Those frames averaged **14.24 FPS**, **9.00 ms game**,
**47.54 ms draw** and **14.85 ms GLdc draw calls**. The budgets
below use those two reports. The fighter count and view reached
by this build's replay differed from the earlier 57.8 ms game-time
run. The 9.00 ms value describes this warm window only.

| Draw scope | Elapsed ms/frame | GLdc ms/frame | Outside GLdc ms/frame |
| --- | ---: | ---: | ---: |
| World visibility and sector scanning | 10.22 | 0.00 | 10.22 |
| Models | 19.54 | 3.07 | 16.47 |
| Particles | 1.59 | 0.41 | 1.18 |
| HUD drawing | 3.84 | 2.78 | 1.05 |
| Shadow-map binding and model-light lookup, nested | 0.12 | 0.00 | 0.12 |
| Overall draw budget | 47.54 | 14.85 | 32.69 |

The four top-level scopes account for about 28.93 ms of the
32.69 ms outside GLdc. The remaining 3.77 ms includes world
batch preparation and submission outside those scopes, texture
uploads (1.70 ms), other overlays and frame overhead. The
shadow/lighting row overlaps its enclosing scopes.

| Game scope | Inclusive ms/frame |
| --- | ---: |
| Entity timer dispatch and thinking | 1.31 |
| Sent event handling | 2.88 |
| Mover updates | 6.84 |
| World clip-move collision | 2.44 |

Mover processing includes collision and some event handling,
so the scope totals overlap. The sampling stack showed
`CPlayerWeapons::UpdateTargetingInfo` and world ray casts.
The sample did not reliably distinguish individual enemy classes.

### Sampling report

The inclusive values below are the area's highest matching
function from `profile_report.py`. A zero means no matching
entry in the retained stack sample list. The stack scan can
still count stale but plausible return addresses after
`d0974ca`. Use the scoped timings above for milliseconds.
The report script's demangling left some C++ names encoded on
this toolchain. The table uses the same report logic after
decoding the remaining symbols with `sh-elf-c++filt -n`.

| Inclusive area | Running samples |
| --- | ---: |
| Game tick | 0.0% |
| Entity thinking and timers | 0.0% |
| Entity events | 0.0% |
| Movement and physics | 0.0% |
| Collision | 0.0% |
| Rendering the view | 44.6% |
| Models | 25.7% |
| Particles | 0.0% |
| Lighting and shadows | 0.0% |
| GLdc | 23.2% |
| Sound | 0.0% |
| Disc and files | 0.0% |

The sampling runtime sent the busiest 40 program counters.
After grouping by function and excluding wait plumbing other
than `irq_restore` as in the report script, they yielded 21
exclusive functions. The remaining exclusive rows are blank.

| Rank | Inclusive function | Running samples | Exclusive function | All samples |
| ---: | --- | ---: | --- | ---: |
| 1 | `CDrawPort::SetOrtho() const` | 100.0% | `irq_restore` | 8.6% |
| 2 | `spinlock_unlock` | 100.0% | `generateElementsFastPath` | 3.7% |
| 3 | `CClientInterface::UpdateInputBuffers()` | 100.0% | `FilterBitmap(long, unsigned long*, unsigned long*, long, long, long, long)` | 2.8% |
| 4 | `CWorldBase_OnWorldRender(CWorld*)` | 100.0% | `memcpy_fast` | 2.0% |
| 5 | `CPlayerWeapons::UpdateTargetingInfo()` | 98.8% | `glPackNormal` | 1.7% |
| 6 | `CStatForm::StopTimer(long)` | 74.6% | `packColour` | 1.7% |
| 7 | `CCommunicationInterface::Server_Update()` | 72.7% | `glPackHalfFloat` | 1.7% |
| 8 | `sqrt` | 67.1% | `extend_pixel(unsigned long, short (&) [4])` | 1.3% |
| 9 | `cosf` | 64.2% | `extpix_add(short (&) [4], short const (&) [4])` | 1.2% |
| 10 | `CCastRay::Cast(CWorld*)` | 63.3% | `CRenderer::ScanOneLine()` | 1.1% |
| 11 | `CCastRay::TestModelCollisionBox(CEntity*)` | 58.4% | `_ieee754_sqrt` | 1.1% |
| 12 | `mutex_unlock_common` | 58.0% | `CModelObject::RenderModel_View(CRenderModel&)` | 1.0% |
| 13 | `CMappingDefinition::FromUI(CMappingDefinitionUI const&)` | 57.7% | `packSubmission` | 0.7% |
| 14 | `CInput::ScanJoystick(long, long)` | 57.0% | `CRenderer::AddPolygonToSurfaceStack(CScreenPolygon&)` | 0.7% |
| 15 | `fprintf` | 56.7% | `__movstrSI12_i4` | 0.6% |
| 16 | `CDrawPort::SetProjection(CAnyProjection3D&) const` | 56.5% | `twid_compute_index` | 0.4% |
| 17 | `CGame::GameRedrawView(CDrawPort*, unsigned long)` | 55.5% | `extpix_adds(short (&) [4], short const (&) [4])` | 0.4% |
| 18 | `CTString::CTString(char const*)` | 55.4% | `memcpy` | 0.3% |
| 19 | `CTString::operator=(char const*)` | 54.8% | `extpix_mul(short (&) [4], short const (&) [4])` | 0.3% |
| 20 | `CGame::ConsoleKeyDown(SSAM_DC_MSG)` | 53.7% | `copysignf` | 0.3% |
| 21 | `Vector<float, 3>::Length() const` | 53.1% | `L_store_long_loop` | 0.3% |
| 22 | `PeekMessage(SSAM_DC_MSG*, void*, unsigned long, unsigned long, unsigned long)` | 52.4% |   |   |
| 23 | `DoGame()` | 52.2% |   |   |
| 24 | `CWorld::CastRay(CCastRay&)` | 50.9% |   |   |
| 25 | `SubMain(void*, void*, char*, int)` | 50.8% |   |   |

## On/off comparison from the same checkpoint

These are frame-weighted averages of the three complete timing
reports inside the first 2,400 VBlanks of each restore.

| Indexed default reuse | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame |
| --- | ---: | ---: | ---: | ---: |
| Off | 14.60 | 7.77 | 47.32 | 14.80 |
| On | 15.66 | 7.24 | 43.88 | 11.36 |

Total draw time fell by 3.44 ms per frame and GLdc time by
3.43 ms (23%). The rate increased 7.3%. In the corresponding
30-second enabled sample, `glPackNormal` and `glPackHalfFloat`
both dropped out of the 40 busiest emitted PCs. The trial's
measured improvement is in drawing. The small game-time
difference is a per-rendered-frame result with a higher
rendering rate, so it does not establish a simulation speedup.

Both runs ended at sequence 1,730. The player position,
health, and tick matched at all 203 common sampled sequences.
The overall entity hash matched at 187 of 203. Samples are
taken on VBlank and can land partway through a simulation
tick, so that check does not certify exact enemy trajectories
throughout the replay.

### Repeat with scoped timers disabled

The same checkpoint was restored again for 2,400 VBlanks per mode,
with sampling enabled and `profilephases` disabled. This repeated
the gain without the additional phase probes.

| Indexed default reuse | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame |
| --- | ---: | ---: | ---: | ---: |
| Off | 14.56 | 7.76 | 47.28 | 14.83 |
| On | 15.66 | 7.27 | 43.85 | 11.40 |

Ticks, player position and player health matched at all 144
common sampled sequences. The living-entity health signature
matched at 141 of 144 and converged by the next recorded sample
at each mismatch. Final living-entity health and position
signatures both matched at sequence 1,410, with 168 living
entities in each run.
