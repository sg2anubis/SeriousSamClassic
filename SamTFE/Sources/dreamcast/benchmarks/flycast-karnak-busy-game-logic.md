# Karnak busy-fight collision and targeting

The stock 16 MiB warm replay spent most of its busy game frame in mover updates. The initial full 30-second profile window measured 53.36 ms/frame in game work, 45.79 ms in movers and 30.81 ms in the world-collision scope. Earlier windows had more concurrent activity. The sampled non-zoning brush scan accounted for 5.6% exclusive in an early profile. The double-precision math hotspot is covered by the separate sqrt work.

The `profilephases` breakdown adds timing for brush-cache construction, brush and model clipping, the non-zoning scan, ray casting, ray tests against model collision boxes, and weapon targeting. The targeting probe lives in the First Encounter `Entities/PlayerWeapons.es` script. Tests use the configurable Dreamcast controls and preserve collision order.

## Trial

`snapshotbrushbounds` is off by default. The non-zoning scan takes a local copy of the movement bounds once at sector entry. The constructor already calculates the movement box for the entire clip operation. The copy lets the SH-4 compiler keep the bounds independent of writes through the clip object. The existing strict comparisons, passable flag, candidate order, polygon tests and queued pass events are shared. The trial allocates zero heap bytes. A host test matched all 262,144 contact decisions, including 32,542 contacts and cases with touching bounds, signed zero, infinity and NaN.

## Busy phase split

The instrumented disc SHA-256 was `233ddd2fd0d99eaff961480994f8ec7414d9ddaa1125779d23af889eb88e67b6`. The test used the same stock campaign assets, Normal, fast GD-ROM and the seven prior speed trials. A no-fire movement warm-up exposed two consecutive busy intervals before the hold-fire checkpoint. These are measured elapsed times per rendered frame. Event dispatch and ray casting can run inside other scopes, so the numbers overlap.

| Scope | 62.5 ms game window | 212.9 ms game window |
| --- | ---: | ---: |
| Entity timers and thinking | 5.770 | 99.619 |
| Event dispatch | 10.323 | 111.356 |
| Mover updates | 55.413 | 110.918 |
| World collision | 37.976 | 74.958 |
| Near-polygon cache rebuild | 0.325 | 0.691 |
| Clip against brushes | 31.473 | 62.632 |
| Non-zoning brush scan | 12.107 | 22.491 |
| Clip against models | 5.810 | 10.955 |
| All ray casts | 8.951 | 18.973 |
| Ray tests against model boxes | 2.427 | 4.405 |
| Weapon targeting | 3.120 | 5.062 |

The render cadence was 9.85 and 3.90 FPS in these windows. Weapon targeting includes its cast. The non-zoning scan is inside brush collision.

## Same-checkpoint results

Each pair restored the same input-18 checkpoint and fired for 3,600 VBlanks. Five complete timing records are weighted by rendered frames. The original movement-and-fire tape yielded a repeatable moderate-load fight. The no-fire warm-up was briefly busier, then its enemies cleared rapidly once firing began and before the first complete timing record.

| Route and measurement | Trial | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Non-zoning ms/frame |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Original tape, probes on | Off | 14.779 | 14.372 | 40.809 | 11.631 | 1.174 |
| Original tape, probes on | On | 14.934 | 13.793 | 40.770 | 11.631 | 0.761 |
| Original tape, probes and sampler off | Off | 16.224 | 12.743 | 35.089 | 11.572 | |
| Original tape, probes and sampler off | On | 16.346 | 12.242 | 35.128 | 11.609 | |
| No-fire warm-up, probes on | Off | 15.258 | 5.391 | 47.608 | 13.397 | 0.166 |
| No-fire warm-up, probes on | On | 15.286 | 5.291 | 47.688 | 13.436 | 0.109 |

In the original-tape replay, the scan fell **35.2%** and uninstrumented game time fell **0.50 ms/frame**. The extreme warm-up bucket characterizes the workload before restore. The A/B establishes a gain in the measured encounter windows.

The original-tape sampler-off pair matched player position, health and tick at all 252 common sampled sequences and living-entity health at all 252. Living-entity pose hashes matched at 208. The no-fire warm-up pair matched player and living-entity health at all 248 common sampled sequences and living poses at 246. Both of those arms ended on sequence 1,932 with identical living health and pose hashes. VBlank samples can land during an update, and exact collision contact is separately checked on the host. Stock heap headroom was 228 KiB on the original tape and 248 KiB after the no-fire warm-up. The switch remains opt-in.
