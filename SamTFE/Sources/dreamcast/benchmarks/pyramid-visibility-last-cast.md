# Pyramid visibility: how much reuse would one entry capture?

Stock 16 MiB Flycast with `clipsectorbox` and `clipbrushbox` enabled. The `fastmarkerscan` control was off for this sample. The detailed replay ELF at local commit `eb18d34` has SHA-256 `fa90e0af25b6568864cbb2ee176f665d2c34c73f5fabae8e0d5ec2ba04375482`. The old nine-Kleer save contains the older guest executable, so this build recreated the native nine-Kleer opening. It started at approximately (0.36, 0.00, -223.00) with IDs 3156, 3157, 3166, 3167, 3170, 3171, 3176, 3177 and 3195. God mode and weapon supplies were route fixtures. Counts include only the first 360 simulation ticks.

A fixed table recorded the six float words from `EnemyBase::IsVisible` for each caster's last cast within the tick. A separate per-tick table classified repeats anywhere earlier in that caster's tick. The probe measured cold visibility casts as usual and did not substitute cached answers.

| First 360 ticks, marker optimization off | Count |
| --- | ---: |
| IsVisible casts | 8,042 |
| Same-caster repeats anywhere in a tick | 3,805 (47.3% of all casts) |
| Matches to the immediately preceding IsVisible call by that caster | **3,805 (100% of the repeats)** |
| Matches only to an older call | **0** |
| Visibility disagreements on same-caster repeats | 0 |
| Overflow in either probe table | 0 |

The matched calls used 1,584,773 µs in aggregate under the timing probes. The previous run's **5,072** repeats were from a different native checkpoint. That capture did not record call order, so its exact immediately-previous fraction is unavailable. Here a single entry per caster covered every repeat with unchanged test inputs.

## Inputs and conditions beyond the two points

- `CCastRay::Init` sets the origin entity and initializes flags and ignore pointers. This caller sets `TT_NONE` and clears `cr_bHitTranslucentPortals`. The initial hit distance is the length of the segment plus epsilon. Cache only the resulting boolean from `IsVisible` so `IsVisibleCheckAll`, continuation casts, different flags and callers that need hit details retain their normal behavior.
- `AddSectorsAroundEntity` seeds the traversal from the caster's current `en_rdSectors`. `TestThroughSectors` skips the origin and ignored entities. The caller's origin identity and current sector links therefore matter even with equal endpoints. Cross-caster reuse is outside the tested design.
- Portal and occluder polygons can walk their `bpo_rsOtherSideSectors` links. Recursion uses `cr_ulPassablePolygons` and `cr_bHitPortals`. The direct whole-world path separately reads `cr_bHitTranslucentPortals`. `IsVisible` takes the origin-seeded recursive path.
- Linked brush membership, selected mips, hidden flags, polygon flags, polygon planes and edges, and portal topology are live traversal inputs. `TT_NONE` excludes models, but linked terrain still runs through `TestTerrain`. Brush visibility can change independently of placement. One such example is `MovingBrush.es` setting `ENF_HIDDEN`.
- No brush placements changed during this sample. A tick and movable-placement generation can conservatively invalidate moving geometry. Within the same tick also account for caster sector relinking and other world changes that can alter traversal, or constrain the cache to a verified span without those changes. A visibility ray reaching a door or lift on retail requires its own test.

No cache was implemented. The benchmark code and the per-caster observer leave collision, navigation, and the visibility result unchanged.

A separate Metropolis bend replay corroborated that one entry captures most reuse. Across 360 simulation ticks it recorded 827 IsVisible casts, 129 same-caster repeats, and 127 repeats of that caster's immediately previous call (98.4% of repeats). The other two matched older calls. Each off/on/off arm gave the same counts. No visibility disagreement, brush placement change, or table overflow was observed. [Metropolis trial](fastmarkerscan-stock16-aba.md#metropolis-bend)
