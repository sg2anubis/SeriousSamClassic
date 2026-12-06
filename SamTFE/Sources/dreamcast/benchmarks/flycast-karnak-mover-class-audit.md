# Karnak mover classes and retry reasons

This stock 16 MiB Flycast audit used the input-16 checkpoint, a no-fire movement warm-up, and short fire bursts during the replay. Diagnostic CDI SHA-256 `2b507ba473c0a002530f7228b7427101557dfb58464b2e1b214013aca32f3270`. The temporary counters reported compiled engine classes. For example, the Marsh Hopper is `Gizmo`, and launcher grenades are a subtype of `Projectile` in this build. Projectile counts combine subtypes.

The busiest complete 10-second window ended at VBlank 15,936. It averaged 52.3 ms of game time per rendered frame, with 178 mover passes. All 1,982 visits, 6,765 attempts and 3,651 consumed-budget entries reconcile with the frame-level collision counters. The earlier more heavily loaded window with 14,451 attempts used a different executable and encounter trajectory.

| Entity class | Mover visits | Full movement entries | TryToMove entries | Actual recursive entries | Consumed-budget entries | TryToMove clips | Zero-motion entries |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Gizmo (Marsh Hopper) | 1,117 | 1,103 | 4,792 | 1,910 | 2,988 | 4,792 | 2 |
| Debris | 289 | 289 | 548 | 26 | 132 | 340 | 0 |
| Eyeman | 105 | 105 | 385 | 194 | 231 | 385 | 6 |
| Player | 178 | 178 | 356 | 0 | 0 | 178 | 178 |
| Scorpman | 105 | 105 | 356 | 105 | 172 | 356 | 13 |
| Headman | 137 | 137 | 264 | 15 | 72 | 178 | 42 |
| Projectile | 51 | 51 | 64 | 5 | 56 | 61 | 0 |
| **Total** | **1,982** | **1,968** | **6,765** | **2,255** | **3,651** | **6,290** | **241** |

Visits can include repeated visits to the same entity during one pass. Consumed-budget entries follow the earlier counter and include the asynchronous initial no-retry attempt. Actual recursion counts entries made while another `TryToMove` is still on the stack. The broader collision counter reported 6,839 world clips, including calls outside the direct `TryToMove` clip branch, such as step probes.

| Entity class | Clipped by a model | Brush slide recursions | Model slide recursions | Step attempts | Successful steps |
| --- | ---: | ---: | ---: | ---: | ---: |
| Gizmo | 2,525 | 331 | 1,579 | 180 | 1 |
| Debris | 0 | 26 | 0 | 0 | 0 |
| Eyeman | 162 | 70 | 124 | 0 | 0 |
| Player | 0 | 0 | 0 | 0 | 0 |
| Scorpman | 135 | 18 | 87 | 6 | 0 |
| Headman | 0 | 15 | 0 | 0 | 0 |
| Projectile | 0 | 5 | 0 | 0 | 0 |
| **Total** | **2,822** | **465** | **1,790** | **186** | **1** |

A model block and the slide that follows can count in both columns. Brush slides include floors and walls. The class table includes every class with activity in the window. Items and separately classified gibs contributed zero audited visits. Gizmo accounted for **70.8% of entries**, **84.7% of actual recursions** and **88.2% of model slide recursions**.

The audit recorded 241 entries with zero current, desired, intended and applied translation and zero current and desired rotation. The stricter rest test also required no supporting entity, no applied field acceleration, and no enabled nonzero gravity or gravity reorientation. That test found **zero resting full entries and zero resting clips** in the busiest window and across all three complete warm records. The three-record totals were 2,744 visits, 8,160 attempts and 2,288 actual recursions. Zero nominal motion alone is insufficient to skip collision work.

The temporary audit was removed after the run. The production change is this report.
