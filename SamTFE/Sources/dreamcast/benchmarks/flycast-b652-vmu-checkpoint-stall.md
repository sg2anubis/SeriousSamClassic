# b652 VMU checkpoint write timing

The four-block `SSAMTFE.SAV` write blocks the game thread for **741–770 ms** in Flycast. In these runs it completed **after the first rendered world frame**, during the opening camera in Hatshepsut or the opening NETRICSA sequence in Karnak. This is an observation of emulator VMU timing. Hardware may differ. Halo reported 1.3–1.7 s for its own saves. [Halo VMU hitch observations](https://github.com/JiltedValkyrie/dc-forerunner/blob/d6d6e0cb6cc4525798e8b27429c2687ee8dd4288/docs/PERFORMANCE.md)

| Map | Loading redraw interval | First world frame VBlank | Checkpoint completion VBlank | Completion after first world frame | Save ms | Following settings write ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Hatshepsut | 200 ms | 6,455 | 6,672 | 3.617 s | 760 | 1,417 |
| Hatshepsut | 500 ms | 6,424 | 6,640 | 3.600 s | 741 | 1,417 |
| Karnak | 200 ms | 11,245 | 11,628 | 6.383 s | 770 | 1,417 |
| Karnak | 500 ms | 11,166 | 11,544 | 6.300 s | 747 | 1,426 |

Stock 16 MiB Flycast, fresh emulated VMUs, A1 chosen for writes. Both repeats gave the same checkpoint completion VBlank and the same elapsed checkpoint write time per arm. The marker is the first rendered world frame, not the start of player control. Hatshepsut's camera started before both saves. Karnak saved with the opening computer active and before the sustained controllable replay at VBlank 11,817 or 11,737. One run briefly satisfied the gameplay heuristic before NETRICSA opened and invalidated that marker. The VMU's built-in stopwatch covers the synchronous file-writing section, with negligible post-call cleanup before the log. It excludes package construction and LCD-idle waits before the write. The separate settings and progress write added about 1.42 s of synchronous VMU work just afterward.

## Proposed handoff to the VMU owner

The player captures the checkpoint after initialization or arrival. `DCVmu_Poll()` writes the pending payload synchronously from `DoGame()` once the LCD is idle, so a checkpoint ready during early scene rendering can stall that loop. Keep capture at the current state boundary. Try flushing the ready checkpoint and a pending progress update once within the level-start presentation, after player initialization and before handing over input. Stop queuing LCD updates for the short flush, preserve the normal retry and failure handling, and show the final loading view while the write is in flight. Measure both files separately on hardware and verify that Continue restores the same checkpoint. This report changes no VMU code.
