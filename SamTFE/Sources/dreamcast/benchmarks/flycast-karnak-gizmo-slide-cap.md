# Karnak Marsh Hopper one-slide cap A/B

The default-off `gizmoslidecap` experiment removed later model-slide recursions as intended, but game time rose in both pairs and combat timing changed. The prototype was removed after measurement.

## Method

All four stock 16 MiB Flycast arms restored the same input-16 Karnak checkpoint and ran the same 2,400-VBlank input tape. The cap retained initial contacts and the first model slide per Hopper movement chain. It skipped the recursive call at a later model slide, after the parent contact had already been dispatched. Neither brush slides nor stair handling used this cap.

The timing table uses the three complete reporting windows in each arm, which exclude the first dense partial interval after restore. The event analysis covers the whole replay, including its dense start. The contact probe logged a directed event for each Hopper recipient of a movement contact. The damage probe logged the 10-point impact call from the Hopper attack handler. The replay used `please god`, so the damage metric is the attempted hit and its simulation tick. There was no event-buffer overflow.

| Timing / sampler | FPS off to on | Game ms/frame | Draw ms/frame | Headroom |
| --- | ---: | ---: | ---: | ---: |
| Both on | 18.127 to 17.986 | 6.159 to 6.540 | 36.860 to 36.941 | 180 KiB both |
| Both off | 18.707 to 18.548 | 5.618 to 5.949 | 34.319 to 34.267 | 180 KiB both |

In the complete busy profiled interval, the cap rejected 211 later slides and executed zero corresponding child clips. The profiled whole-world clip scope still rose from 1.142 to 1.309 ms/frame across complete windows because the fight evolved differently. The sampler-off game's first complete interval rose from 12.3 to 13.7 ms/frame. The observed peak heap break was 0x8cfc3000 in every arm.

## Combat timing

Both A/B pairs produced the same event totals and exact matches. The two first player impacts matched. Hopper 5885's third impact went from game time 34.89975 s to 34.94975 s, one simulation tick later. Subsequent events had additional differences. Player state matched at the common sampled ticks because the route was stationary and invulnerability was enabled. Living-entity health matched at only 11 of 84 common profiled checkpoints and 11 of 153 without profiling.

| Event | Off | On | Matched at exact tick, Hopper and target |
| --- | ---: | ---: | ---: |
| Directed Hopper movement contacts | 943 | 1,640 | 346 |
| Hopper impact damage calls | 14 | 12 | 2 |

The trial CDI SHA-256 was `da5f533a3a83dd5863e300af18fe76601e75bae3f2c2553cec9808594f7d0190`. [Earlier ordinal and clip measurements](./flycast-karnak-gizmo-slide-ordinals.md)
