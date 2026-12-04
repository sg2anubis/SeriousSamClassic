# Karnak Marsh Hopper slide retry proposal

Marsh Hopper (`Gizmo`) model slides are the largest measured group of true movement retries. The busiest complete class-audit interval recorded 1,579 of them, out of 2,255 true recursive entries and 6,765 total movement attempts. This group alone accounts for 70.0% of the recursive entries and 23.3% of all attempts. Marsh Hoppers also made 331 brush-slide retries. Their 180 stair attempts produced one success. [Mover class audit](./flycast-karnak-mover-class-audit.md)

## Proposed trial for owner review

Allow one model slide per Marsh Hopper movement chain. Keep initial collision detection, the first model contact and its slide, normal brush and stair handling, and the existing behavior for players, projectiles, and other enemies. At a later model block in the same chain, finish via the existing early return for a slide too small to pursue. A retry counter scoped to the current mover and chain would track model slides separately from brush slides.

In `CMovableEntity::TryToMove`, the collision can update the support reference and issue `SendTouchEvent`. The first slide projects the remaining translation onto the clipping plane, while a second plane can redirect it along the intersection. The code then adds a small separating translation and any safe part of the original movement before testing the resulting move again. Later attempts can therefore change where a Hopper ends the tick, what it touches, and when it reaches attack range. Those changes can affect damage timing even if the attack logic itself stays the same. The proposal requires an owner decision. This report makes no gameplay change.

The 1,579 calls are the ceiling for the directly targeted group if all its model slides were removed. A one-slide allowance preserves some of those calls. The existing probe grouped retries by cause without tracking their order per chain or the blocking model's class. To size the actual opportunity, count how many model slides are second or later within one chain, record blocker class, and measure clip time spent in those retries. Any approved test should compare a fixed-input fight, movement around a model near a wall, and Hopper contact and damage timing on stock 16 MiB. No FPS or memory savings have been measured for this proposal.

## Gameplay-preserving follow-up

The grid candidate enumeration is a narrower target. Probe how often successive retries query the same grid rectangle without membership changing. Exact reuse would require the same world and cell range, a membership revision covering every mutation, and identical candidate order. Contact tests and events would still run on every retry. The earlier grid-query scope averaged 1.35 ms/frame, which bounds the work available there in that profile. Measure repeat frequency before adding a cache. [World collision profile](./flycast-karnak-world-collision.md)
