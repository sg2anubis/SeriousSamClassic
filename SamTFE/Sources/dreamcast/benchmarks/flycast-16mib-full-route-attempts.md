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

### Cold rocket explosion on the opening route

A follow-up held the right trigger at full pressure while moving and
cycling weapons. The stronger input fired the rocket launcher before
reaching the grenade launcher. With the stored-launcher media and an
experimental stock sweep, the stock-RAM run reached X 771.75 before an
8,192-byte read-ahead allocation failed in `CTFileStream::Open_t`. The
last reported component was `ExplosionRocket/ExplosionRocket.mdl`. The
report is at component granularity. The allocation can belong to an
asset opened while that component loads.

The 32 MiB run used the same stored-launcher media with the original
executable. It passed the failing request, loaded the two explosion
models and logged the blast and shockwave textures. Its heap peaked at
`0x8d031000`, 260 KiB above the stock ceiling, and fell to `0x8cff7000`
at frame 804. It reached X 769.66 with 200 health. An attempted Flycast
screenshot paused the control at that point.

The stock sweep yielded zero measured bytes before the failure. It was
removed from the candidate and the later tests use the engine's existing
stock lifetime rules. Run IDs are `full-tourist-12-reclaim-16` and
`full-tourist-12-grenade-control-32`.

The next disc stored five unchanged rocket explosion and shockwave entries.
Their expanded ZIP payloads add 162,749 bytes, and the CDI grew by
186,844 bytes. The heap passed the earlier 8 KiB request and stopped at
a requested 232 KiB heap extension. The break was `0x8cfeb000`, 20 KiB
below the ceiling, with the player at X 771.25. A one-sector read-ahead
trial on the same media left 36 KiB below the ceiling and stopped in the
same cold load, so the trial was removed. Run IDs are
`full-tourist-12-grenade-rocket-16` and
`full-tourist-12-smallwindows-16`.

The rocket explosion texture has 12 frames at 64 × 64. Its first frame
is gray and its second is colored. The frame-streaming loader had used
the full buffer whenever the first frame was gray. It now reads ahead
until it can choose the same format as the full loader, then uploads
one frame at a time with that format. The explosion needs 21,844 bytes
of CPU frame storage instead of 262,128 bytes, a reduction of 240,284
bytes before read-ahead and upload scratch.

The first run with this change selected the grenade launcher earlier
in the route, leaving the rocket explosion untested. The grenade launcher
reached `Body.mdl`, where allocating the 315-polygon array requested
7,564 bytes with only 4 KiB of heap headroom. It stopped at X 777.90
with 200 health. This run is `full-tourist-12-part-stream-16`.

Hatshepsut completed a 60-second stock-RAM regression with the texture
change and the combat archive. Flycast rendered 535 frames after the
gameplay marker. Loading headroom was 5,272 KiB with 16/8/184 KiB of GLdc
list capacity. Gameplay headroom was 5,204 KiB with 32/8/176 KiB of list
capacity. This run is `hatshepsut-combat-stream-regression-16`.

A direct rocket selection after closing the briefing reproduced the
explosion load on stock RAM. The 16 MiB run loaded the blast and
shockwave effects, passed the earlier failure point at X 771.25 and
reached X 735.75 with 200 health. It ran 968 VBlanks after the final
gameplay marker and then failed on a 756-byte `CDebris` allocation.
The heap hit `0x8cfef000` with 4 KiB of headroom. KallistiOS requires
the break to stay below `0x8cff0000`. This run is
`full-tourist-12-rockets-direct-16`. The test-only configuration bound
the standard rocket weapon group to D-pad Up.

### Compact in-memory model polygons

The Dreamcast model polygon now stores its surface index and the mask
renderer flags in one 32-bit field group. Each record drops from 24 to
20 bytes. Model files still use the original serialized surface index.
At the matched Karnak post-entity checkpoint, the same 108 loaded models
used 1,183,836 bytes of model data, down from 1,217,948 bytes. That saved
34,112 bytes across 8,528 retained polygons. Total live heap fell by
34,328 bytes, from 11,730,588 to 11,696,260 bytes.

The same 16 MiB run fired the rocket through its explosion on the
opening route and switched to the grenade launcher at X 774.95. It
reached the body texture and then ran out of RAM on a 4,180-byte model
allocation. It had 4 KiB of headroom when it stopped. The run ID is
`full-tourist-12-combat-polygons20-16`.

### Release inactive weapon assets when stock RAM runs low

The `weaponcachepressure` option releases weapon models and textures
held only by the player weapon or animator component table. It checks
at most every two seconds in single-player when the heap break is within
768 KiB of the stock ceiling. Active references keep assets loaded.
Choosing an evicted weapon again loads its assets through the existing
component lookup. The Dreamcast stock sweep does not allocate a separate
list of objects to release.

Three sweeps reclaimed 113,440 B, 99,448 B and 15,800 B of live heap.
These are changes at the three sweep points. The stock-RAM run loaded
and fired both launchers, reached X 724.10 with 200 health and stopped
1,864 VBlanks after its final gameplay marker. After loading the grenade
projectile and bounce sound, the engine requested 32 KiB of heap growth
with 24 KiB left below the ceiling. The run ID is
`full-tourist-12-combat-cache-16`.

Disabling engine profiling with `-DDC_PROFILE=OFF` on the same build
removed 31,676 bytes of text and 6,496 bytes of BSS. The loading peak
left 424 KiB under the stock ceiling, up from 380 KiB with profiling.
The run reached X 681.41 with 196.65 health and entered the next enemy
encounter. It stopped 2,333 VBlanks after its gameplay marker on a 32 KiB
heap extension with 20 KiB remaining below the ceiling. The run ID is
`full-tourist-12-combat-no-profile-16`.

Hatshepsut passed its 60-second stock regression with compact model
polygons, the weapon cache switch and `DC_PROFILE=OFF`. It rendered
646 frames after the final gameplay marker. Loading and gameplay
headroom were 5,368 KiB and 5,296 KiB, with GLdc capacities of 16/8/184
KiB and 32/8/176 KiB. The run ID is
`hatshepsut-model-cache-release-regression-16`.

### Reclaim assets shared by both player weapon tables

A live inspection found 11 models or textures with two references apiece,
one in the first-person weapon table and one in the player animator table.
The sweep now counts references from both tables and releases an asset only
when that count matches its stock reference count.

The first three sweeps freed 144,640 B, 336,360 B and 182,840 B. Their
combined 663,840 B was 435,048 B more than the first three sweeps of the
preceding `DC_PROFILE=OFF` run. That sum measures release events rather
than an instantaneous reduction in peak heap commitment.

| Stock 16 MiB phase | Headroom | GLdc list capacity |
| --- | ---: | ---: |
| Loading | 424 KiB | 16/8/144 KiB |
| First gameplay minute | 364 KiB | 32/8/144 KiB |
| Through the recorded death | 220 KiB | 32/24/160 KiB |

The player fired both launchers, crossed the courtyard, navigated around
the divider and reached X 657.50. The first negative-health sample was
frame 6,300, about 6 minutes 29 seconds after the final gameplay marker.
The attempt ended in combat with zero reported heap failures. The run
ID is `full-tourist-12-combat-shared-cache-16`.

The 32 MiB allocation trace used the same optimizations. It added an
allocation ring and disabled identical-code folding for attribution. At
the combat peak its heap was still 52 KiB below the stock ceiling, with
32/16/184 KiB of GLdc lists. The five largest aggregate live allocations
were brush polygons (1,390,168 B), shadow-layer pages (1,142,784 B),
brush vertices (522,060 B), eight-bit model animation vertices (517,952 B)
and light entities (426,880 B). The ring had zero lost events, unmatched
frees or duplicate live addresses through that peak. This expanded run
also ended in combat. Its run ID is `full-tourist-12-combat-trace-32`.

A second 16 MiB attempt with a dedicated Minigun binding and lower stick
sensitivity died at the earlier doorway at X 685.25, about 67 seconds
after the gameplay marker. It had 368 KiB of gameplay heap headroom and
zero reported heap failures. The test-only controller preset left the
executable and world data unchanged. Its run ID is
`full-tourist-12-endurance-16`.

## Karnak static lighting

The 32 MiB trace attributed 1,142,784 live bytes to shadow-layer pages at
the combat peak. The port already used the smallest standard static
shadow texture setting. The `karnakflatshadows` option targets the
resident layer records and masks in single-player Karnak. It samples the
existing mixer at a coarse mip and stores one RGB565 color per eligible
polygon. Moving brushes and maps with targetable, animated or transient
static lights retain their layers. Dynamic lights still blend over the
baked color. Eligible surfaces lose fine static shadow detail, and their
static contribution to model lighting becomes ambient.

The stock 16 MiB build released 26,842 layers and 949,952 B (927.7 KiB)
of live heap across the bake. At the world-ready checkpoint live heap
was 10,737,924 B, down from 11,687,660 B in the earlier unbaked,
non-profiled build. The option adds no bytes to the shadow-map object.
Compared with the preceding shared-cache ELF, `sh-elf-size` reported
1,592 B more text and identical data and BSS sizes.

| Stock 16 MiB phase | Previous shared-cache run headroom | Flat-lighting headroom | Flat-lighting GLdc capacity |
| --- | ---: | ---: | ---: |
| Loading | 424 KiB | 872 KiB | 16/8/160 KiB |
| First gameplay minute | 364 KiB | 680 KiB | 32/8/144 KiB |
| Through recorded death | 220 KiB | 680 KiB | 32/8/144 KiB |

The combat routes differ, so the world-load bake measures the direct
savings. The unassisted flat-lighting run fired both launchers, reached
X 701.26 and died in the opening courtyard fight about 84 guest seconds
after the final gameplay marker. It recorded zero heap failures.
The run ID is `full-tourist-12-flat-lighting-16`.

The stock 16 MiB extended memory stress run used a test-only Flycast Lua
hook to restore health during combat. The route used controller input for
movement, weapons and switches. Enemy spawns, damage, pickups and door
triggers remained active. The player crossed the divider, opened the
statue courtyard's two side switches, used the shrine switch and
returned through its cutscene into the statue courtyard. At X 617.21,
Z 1873.54, the game exhausted RAM 13 minutes 24 seconds after the opening
NETRICSA closed. This route did not reach the level exit.

| Extended stock 16 MiB phase | Headroom | GLdc list capacity |
| --- | ---: | ---: |
| Initial loading | 872 KiB | 16/8/160 KiB |
| First gameplay minute | 688 KiB | 24/8/152 KiB |
| Through allocation failure | 52 KiB | 32/24/232 KiB |

At the failure, a 198,144 B C++ allocation tried to grow the heap by
188,416 B with 52 KiB left below the stock ceiling. The release linker
folded the caller with other eight-byte array allocation instantiations.
The Double Shotgun viewmodel was the only packed MDL with 198,144 bytes
of full-precision animation vertices (192 vertices across 129 frames).
That exact match is a candidate for the failed allocation. The run ID
is `full-tourist-12-flat-assisted-16`.

Hatshepsut completed a 60-second stock regression with the same binary
and switch. It never entered the Karnak bake and rendered 645 frames after
the final gameplay marker. Loading and gameplay retained 5,364 KiB
and 5,296 KiB of headroom, with GLdc capacities of 16/8/184 KiB and
32/8/176 KiB. The run ID is `hatshepsut-karnak-flat-scope-16`.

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
