# Stock 16 MiB longer route attempts

Five larger maps were started from New Game on Tourist using the merged
Dreamcast executable at `66c8567`. The harness selected the opening map,
closed the briefing and sent ordinary controller input. It used the
80-polygon profile, 48 KiB game stack and deferred entity precache from
the campaign regression. These were fresh starts with the level's own
pickup order. A completed run requires the real level exit or, for
The Great Pyramid, the final completion sequence.

## Karnak failed at the grenade launcher

On the baseline disc, the player moved from X 789.50 to X 772.75 on the
opening route. Karnak exhausted stock memory 477 VBlanks after its
playable marker, about 8.0 seconds. The last cold asset named in the log
was `Models/Weapons/GrenadeLauncher/GrenadeLauncher.mdl`.
`CTFileStream::Open_t` requested an 8,192-byte allocation. The heap
break was `0x8cfee000`, with 8 KiB below the KallistiOS limit.

The diagnostic disc used the same executable and stored 12 launcher
entries without ZIP compression. The archive repacker verified entry
order, uncompressed sizes and CRCs. The CDI grew by 859,672 bytes.
The route passed the original failed allocation and reached X 758.73.
It then exhausted memory after opening `GrenadeLauncher/Body.tex`.
The last reported allocation was 6,528 bytes with 4 KiB of heap
headroom. The failure came 1,953 VBlanks after the playable marker,
about 32.6 seconds. The heap had no room to extend to `0x8cff0000`.

| Karnak run | Loading headroom | Gameplay headroom at failure | Gameplay GLdc | Result |
| --- | ---: | ---: | ---: | --- |
| Campaign disc | 296 KiB | 8 KiB | 24/8/168 KiB | 8,192-byte file-open request failed |
| Stored launcher entries | 296 KiB | 4 KiB | 32/8/152 KiB | 6,528-byte request failed after the body texture opened |

This route exposed a cold-asset path outside the earlier three-minute
Karnak replay. The earlier result remains valid for its recorded input
sequence. The longer-route attempt found a stock-memory failure.

Flycast logs use the run IDs `full-tourist-12-merged-16` and
`full-tourist-12-grenade-16`. No engine or world files were changed for
the two tests.

## Other route attempts

The other four maps started and accepted movement on 16 MiB. Each was
also tried with the same digital controller bindings as the earlier
Hatshepsut playthrough. That test-only disc changed the bindings and
kept the executable and world files. The heap headroom below is the
smallest observed across the two attempts for each map.

| Map | Farthest verified route point | Gameplay heap headroom |
| --- | --- | ---: |
| Valley of the Kings | Passed the opening doorway into the first encounter and died in combat | 820 KiB |
| Luxor | Reached the opening courtyard encounter and died in combat | 1,688 KiB |
| Sacred Yards | Crossed the first yard and died near the corner before its exit | 4,268 KiB |
| The Great Pyramid | Reached the desert gate and attempted the encounter there | 1,724 KiB |

These four attempts recorded no heap-allocation failure. None of the
five maps reached its level-completion marker. The courtyard and gate
results cover the observed portion of each route only.

Original runs use the IDs `full-tourist-NN-merged-16` and the digital
retries use `full-tourist-NN-digital-16`, with map numbers 04, 13, 14
and 15. Each run has the serial ring, heap and GLdc samples, controller
events and read-only position telemetry.
