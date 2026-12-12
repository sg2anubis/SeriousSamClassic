# Dreamcast visibility cache on stock 16 MiB

## Build and scope

Production review branch: [dreamcast-visray-cache at 39ad4f7](https://github.com/sg2anubis/SeriousSamClassic/commit/39ad4f75efae013af558f2d67cc3ba726cc7da61). Its source tree matches the local clean production commit `fcc8e99` and is based on `22f897b` (826bcf6 plus fastmarkerscan). Measurement ELF SHA-256: `9af2819e751918ec381a049bc34ae39056c93fa8069a051f2203b4799c1d6068`. The switch defaults off. The separately linked DreamSDK measurement ELF adds a 480-tick action/CRC tape, two scoped timers and a live moving-brush audit. The 64-slot table costs 5,120 B of BSS, plus 32 B of counters and a 4 B generation field. It allocates no per-enemy heap objects.

The key uses ordered caster sector pointers, exact source and destination float bits, caster and target identities, world, tick, geometry generation, manual brush mip factor and the detail-polygon control. Every miss runs the same brush-only cast. Long sector lists and terrain worlds bypass the table. Browse the commits for placement, hidden/zoning flags, world/brush lifecycle, sector/portal relinking and brush mip/geometry invalidation. The level editor's selection-specific visibility commands have no Dreamcast gameplay callers.

Both native checkpoints ran in stock 16 MiB Flycast. Pyramid used a fresh Custom Level, then controller actions to trigger exactly nine active Kleers (3156, 3157, 3162, 3163, 3166, 3167, 3172, 3173, 3181) near (0.28, 0.005, -223.00). Metropolis used native VMU Continue and controller actions to the same bend encounter. God mode and Pyramid's ammo resupply were fixtures. All A/B/A arms restored their map's build-local checkpoint. Both brush switches and fastmarkerscan stayed on while ray cache was off/on/off. The first arm recorded tick-locked actions. The next two replayed the same inputs. The stop value was 480 authoritative game ticks.

The performance-only arms restored the same checkpoint with neutral controller input, all four switches on/off/on and 480 elapsed game ticks. The sampler and legacy profiler were disabled. The tick recorder, CRC calculation, phase timer and audit were disabled. Rates use guest VBlanks at the nominal 60 Hz, rendered frames from the engine frame counter, and elapsed simulation ticks at 20 Hz. Report percentages slightly above 100% as quantization/short-window variation. The 16 MiB configuration applies to system RAM. Retail timing and gameplay still need a hardware pass.

## Pyramid nine-Kleer opening

| Visibility cache | Matched ticks | Visibility ms per frame | Kleer touch ms per frame | FPS | Game speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Off | 480/480 | 46.298 | 52.977 | 1.966 | 48.63% |
| On | 480/480 | 25.872 | 32.847 | 2.044 | 50.56% |
| Off repeat | 480/480 | 46.269 | 52.965 | 1.966 | 48.63% |

Each arm recorded 11,728 visibility questions and 24,065 Kleer touch dispatches over 97 rendered frames. The cache hit 5,230 times (44.6%) and did 6,498 actual casts. Misses: 585 empty/evicted entry, 5,284 tick, 629 endpoint or target, zero generation, sector or bypass. Visibility time fell 44.1%. Touch dispatch time fell 38.0%. Touch includes time spent in visibility, so the savings overlap.

| Probes-off trial | Settings and order | FPS | Game speed |
| --- | --- | ---: | ---: |
| Immediately after the parity replay | All on / off / on | 7.718 / 4.834 / 7.718 | 99.59% / 77.34% / 99.59% |
| Fresh Flycast, same snapshot | All on / off / on | 7.707 / 4.834 / 7.718 | 99.45% / 77.34% / 99.59% |
| Independent switch attribution, fresh Flycast | All off / brush pair / brush pair and markers / all four / cache only / all off | 4.850 / 5.847 / 6.787 / 7.718 / 5.205 / 4.834 | 77.09% / 87.70% / 96.39% / 99.59% / 82.19% / 77.34% |

The first report read arms 3–5 as off/on/off. The harness used the arm number modulo two, so those arms were on/off/on. The independent switch attribution started all-off, reproduced 7.718 FPS with all four on, and returned to 4.834 FPS with all four off. The terminal player position and health matched across the probes-off arms, which ran without enemy CRCs.

## Metropolis bend

The checkpoint was at (551.536, 0.001, -36.033), with a Kleer at 1.6 m and another at 8.0 m. The controller used a brief ghost pass at the third-scarab obstruction during setup. Normal collision was restored before the third pickup, the subsequent four-scarab gate, and the bend.

| Visibility cache | Matched ticks | Visibility ms per frame | Kleer touch ms per frame | FPS | Game speed |
| --- | ---: | ---: | ---: | ---: | ---: |
| Off | 480/480 | 8.850 | 4.258 | 2.396 | 59.41% |
| On | 480/480 | 7.247 | 3.432 | 2.405 | 59.63% |
| Off repeat | 480/480 | 8.793 | 4.216 | 2.396 | 59.41% |

All arms recorded 1,677 visibility calls and 1,961 Kleer touch dispatches over 97 rendered frames. The cache hit 320 times (19.1%) and did 1,357 actual casts. Misses: 230 empty/evicted entry, 1,021 tick, 76 endpoints or target, 30 bypasses, zero generation or sector misses in the measured bend. Visibility time fell about 18%. Touch time fell about 19%. The driver observed 481 elapsed simulation ticks at the VBlank after the 480th recorded CRC.

With replay and phase probes disabled, all four switches on/off/on gave **9.597 / 5.374 / 9.597 FPS**, at **100.14% / 88.94% / 100.14%** game speed. Both on arms rendered 230 frames in 1,438 VBlanks. The off arm rendered 145 frames in 1,619 VBlanks. The probes-off control used neutral input. Player health at the end matched, but position differed across toggle combinations, so the timing runs can sample different positions. The cache-only checksum trial above is the gameplay parity evidence.

## Moving gate audit

On the approach to the bend the game crossed the native first moving gate at x≈228 and the native four-scarab gate at x≈448.5. The monitor recorded 240 actual brush placement changes (sampled at VBlank) across the route. One gate leaf at x=228 moved along Z from 24.56 to 26.81 while the generation rose from 634 to 682. At the four-scarab gate, leaf 1850 moved along Z from 33.75 to 30.00 while the generation rose from 770 to 854. The audit counted **two cache misses on generation** and **zero disagreements out of 21,397 cache hits** rechecked against fresh casts during the route. Timing arms kept this re-cast audit off.

Keep the switch off by default. The paired frame timings and matching tick CRCs support retail review. The 20 FPS milestone still requires further gains and hardware measurements.
