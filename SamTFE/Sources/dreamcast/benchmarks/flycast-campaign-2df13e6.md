# Stock 16 MiB campaign and Tomb exit stress

The continuous run started a fresh Normal game on `2df13e6` and uses one
Flycast process and the README campaign recipe. The merged tree matches the
previously built `f4a1744` disc. Its CDI SHA-256 is
`66e39ed43089e8edc53aeaa1bc0622fe0f3ad77fdf2001c8553105de0d6844ff`.
The run uses `please god` and controller inputs. It records real world links,
keeps player inventory between maps, and measures heap ceiling margin against
the stock KallistiOS boundary at `0x8cff0000`.

| Map | Result | Lowest sampled gameplay headroom |
| --- | --- | ---: |
| Hatshepsut | Real exit into Sand Canyon at VBlank 62,164 | 4,576 KiB at the final door, near `x=-0.5, z=-446.2` |
| Sand Canyon | Real exit into Tomb of Ramses at VBlank 125,288 | 3,868 KiB in the exit canyon, near `x=-81.7, z=71.6` |
| Tomb of Ramses | Real exit into Valley of the Kings at VBlank 202,180 | 1,956 KiB in the final arena, near `x=147.6, z=-399.5` |
| Valley of the Kings | Failed during the river cutscene before the Moon Mountains link | 64 KiB in controllable gameplay on the secret pendulum route. 32 KiB at the failure. |

The Hatshepsut transition reclaimed 560,208 B of engine renderer scratch,
279,352 B of GLdc scratch and 449,352 B of unused weapon assets. It held 42
models immediately after the ordinary departing-world stock sweep.

The Sand Canyon transition carried 44 models after its ordinary stock sweep,
with 3,506,508 B live at that checkpoint. It then reclaimed 437,976 B of engine
renderer scratch, 222,128 B of GLdc scratch and 304,104 B of inactive weapon
stock.

After the Tomb exit and ordinary stock sweep, the campaign held 51 models
with 1,456,633 B of model data and 4,141,908 B live overall. The transition
then reclaimed 584,832 B of inactive weapon stock, 361,672 B of GLdc scratch
and 422,032 B of engine renderer scratch. The earlier failing campaign at
`a1acb8a` held 53 models, 1,591,129 B of model data and 4,604,532 B live at
the same checkpoint. All three exits used the same campaign process and
disc.

Valley reached the first gameplay frame 384.6 seconds after the Tomb link
and passed the previous collision-grid failure point. Minimum sampled
headroom during the transition and load was 1,600 KiB. Valley's preparation
flattened 15,884 shadow layers, releasing 876,504 B before building the
collision grid. The opening minute of controllable gameplay reached
1,280 KiB of sampled headroom near `x=-46.9, z=254.0`.

The player completed both ankh objectives and the final fight, acquired the
Fire Element, and boarded the secret pendulum. A rocket fired while riding
the pendulum was followed by a fall into the river. The river camera started
at VBlank 451,572. The game accepted a Fire/Use skip at 451,692 and NETRICSA
entered state 2 at 451,707. Rendering stopped at frame 90,409, near
`x=-281.7, y=-120.8, z=-602.9`. The logged allocation failure occurred at
VBlank 452,634. No world link was dispatched.

```text
SSDC: cutscene camera started at 5906.2 s (skippable with Fire/Use: yes)
SSDC: Fire/Use pressed during cutscene: skipping
SSDC: status: RAM 96 KB left of 16 MB, 10.3 fps, game speed 51%
SSDC: status: RAM 96 KB left of 16 MB, 0.0 fps, game speed 0%
Out of memory. Requested sbrk_base 0x8d00b000, was 0x8cfe8000, diff 143360
```

The requested break was 108 KiB beyond the stock ceiling. The guest status
counts an additional 64 KiB compared with that ceiling. The trace captures
heap growth and NETRICSA state but does not identify the allocating caller.
Moon Mountains through The Great Pyramid remain untested in this
continuous run.

## Focused Valley statistics replay

The follow-up starts Valley directly on Normal in stock 16 MiB Flycast.
After the opening briefing, it uses the built-in marker 16 to stage the
player on the far bank. Controller movement into the river triggers the
same camera and opens the NETRICSA statistics tab. This test does not
carry the preceding campaign's assets or fight history.

The Dreamcast map renderer now obtains only the icons in the level mask.
The standalone Valley loading screen obtained one icon instead of 15.
The first world-texture progress mark arrived 896 VBlanks earlier
(14.9 emulated seconds). The mark reported 1,714 KiB of texture VRAM in
use, down from 2,122 KiB. The initial map render still required about
340 KiB of heap growth in both builds. The control uses the campaign
`2df13e6` executable and the candidate also contains the build-number
change from `77a8439`.

The icon-filtering build rendered the river statistics and reached the
ordinary Oasis link at VBlank 41,320. Its highest break while rendering
the statistics was `0x8ce7d000`, leaving 1,484 KiB against the stock
ceiling. The largest sampled map texture buffer was 349,524 B, for one
background tile. The existing renderer cleanup at this link reclaimed
369,216 B of engine scratch. The original continuous failure had only
32 KiB of heap-growth margin when the statistics opened.

| Standalone river replay | Icons obtained on statistics | Peak statistics break | Stock headroom | Actual world link |
| --- | ---: | --- | ---: | --- |
| `2df13e6` control | 15 | `0x8ce7b000` | 1,492 KiB | Oasis |
| Visible icons only | 1 | `0x8ce7d000` | 1,484 KiB | Oasis |
| Visible icons and renderer cleanup | 1 | `0x8ce79000` | 1,500 KiB | Oasis |

All three runs then loaded Oasis and ran for at least a minute after its
opening briefing closed. The renderer-cleanup run kept 1,972 KiB of sampled
heap-growth headroom in that minute.

The renderer cleanup returns transient world-rendering buffers when
single-player end-of-level statistics open with 2 MiB or less of
heap-growth headroom. It released 369,208 B of live heap before the
statistics render in the focused run. Cleanup improved the sampled peak
headroom by 16 KiB compared with the icon-filtering build. The background
still used a contiguous 349,524 B frame buffer. The focused runs have
different renderer activity and allocation layouts from the continuous
campaign, so these results do not establish a pass at the original
32 KiB checkpoint.

A new continuous 16 MiB Normal run was started on `8609e6c` with the
same campaign asset recipe. Its CDI SHA-256 is
`eb7df7d79d2e963e72ae9b0b13b7f60e9b163221f94c94e9fa1647fa9031473b`.
The first timed controller replay diverged in Hatshepsut. A fresh Normal
game on the same disc uses the recorded opening approach followed by
position-guided controller input, with `please god`.

The position-guided replay completed Hatshepsut and triggered the real
Sand Canyon link at VBlank 47,968. Its lowest sampled gameplay
heap-growth headroom was 4,568 KiB by the exit door at
`x=-0.7, y=34.0, z=-446.2`. The usual departing-world stock sweep left
42 models, matching the original run at this checkpoint.

The same process completed Sand Canyon and triggered the real Tomb of
Ramses link at VBlank 103,212. Its lowest sampled gameplay headroom was
4,140 KiB in the exit canyon at `x=-63.2, y=-9.7, z=96.5`. The departing
stock sweep left 39 models and 3,192,012 B live.

Tomb of Ramses triggered the real Valley link at VBlank 182,628.
Gameplay reached 1,908 KiB of sampled headroom at
`x=147.4, y=62.0, z=-409.5`, by the final arena gate. The new cleanup
released 411,800 B of live renderer scratch before the Tomb statistics.
After the ordinary departing-world stock sweep, the session held 51
models, with 1,454,065 B of model payload and 3,761,108 B live overall.
That is 380,800 B less live heap than the corresponding checkpoint in
the first continuous run, with controller and combat differences
between the two runs. The historical 53-model checkpoint is still
unreproduced.

The replay crossed Valley's collision-grid preparation and reached the
first gameplay frame at VBlank 205,085, 374.3 emulated seconds after the
Tomb world link. The load kept 1,600 KiB of minimum heap-growth
headroom. The first minute after NETRICSA closed kept 1,432 KiB.
Valley completed the ankh objectives and the final arena. The player
boarded the secret pendulum and fell into the river, triggering the same
exit statistics as the first run. The lowest sampled gameplay headroom
was 112 KiB, first observed on the east bank near
`x=-256.8, y=-104.0, z=-610.4`.

The camera started at VBlank 384,768. The controller skipped it at
384,888 and NETRICSA entered state 2 at 384,902. Clearing renderer
scratch reclaimed 580,928 B of live heap. Rendering stopped at frame
76,809 near `x=-285.7, y=-117.9, z=-605.5`. The run dispatched no world
link.

```text
SSDC: NETRICSA statistics renderer scratch release: 580928 B
Out of memory. Requested sbrk_base 0x8cffb000, was 0x8cfd4000, diff 159744
```

The requested break exceeded the stock ceiling by 44 KiB. The allocator
reported about 100 KiB free inside the heap just before the camera
skip. The scratch release reduced live allocations without ensuring a
contiguous block for the next request. Moon Mountains through The Great
Pyramid still need continuous qualification.

## Map texture decoding under heap pressure

The four campaign map background tiles already upload their decoded pixels
individually. Sampling the stock loader during a focused Valley replay
observed one background frame buffer at a time, reaching 349,524 B. Moving
the uploads into the draw calls therefore did not remove that allocation.

A first prototype retained the engine's ordinary smaller map mip during
the river statistics. In the focused stock 16 MiB replay, the highest
heap break between the river camera and the end of statistics dropped from
`0x8ce79000` to `0x8ce17000`, adding 392 KiB of heap-growth margin.
The prototype crossed the real Oasis link at VBlank 33,340 and reached
Oasis gameplay at 50,575. Its first minute after the briefing kept
1,892 KiB of sampled headroom. Both focused runs used a fresh Valley
session and the same built-in starting marker for the river approach.

The final candidate holds the background tiles at 128×128 when at most
2 MiB of heap growth is available. The texture sampler confirmed
87,380 B of decoded frame storage per tile, down from 349,524 B at
256×256. Each tile also uses a 1,536 B source strip while downsampling.
The campaign map uses the original screen coordinates.

To reproduce allocation pressure in the focused replay, both Flycast
instances booted with 16 MiB. The test harness temporarily limited the
KallistiOS allocator to 112 KiB of additional heap growth immediately
before entering the river. It held that ceiling through the statistics
and restored the normal ceiling at the real Oasis world link.

| Focused Valley river replay | Control | 128-pixel background tiles |
| --- | ---: | ---: |
| Heap break when the test applied its limit | `0x8cdf6000` | `0x8ce00000` |
| Temporary heap ceiling | `0x8ce12000` | `0x8ce1c000` |
| Peak heap break under the limit | `0x8ce0f000` | `0x8ce18000` |
| Result | Out of memory during statistics at VBlank 33,264 | Real Oasis world link at VBlank 33,304, with 16 KiB of growth margin |

The control tried to grow the heap by 262,144 B to `0x8ce4f000`.
The candidate used 96 KiB of the 112 KiB test budget. Its test CDI
SHA-256 is `47301e0c873d54c38187f8cbf5e2ed5a05cb9e5b6575d4cf31925624eaf9ae59`.
After restoring the stock ceiling, the candidate reached Oasis gameplay
at VBlank 50,553. Its first minute after NETRICSA closed kept 1,888 KiB
of sampled headroom.
The temporary ceiling controls total heap growth. The continuous campaign
has a different allocation history and heap layout.

## Continuation on the map texture fix

A new Normal campaign uses one stock 16 MiB disc at commit `151e192`.
Its CDI SHA-256 is
`b598cf6c227d9be941a152392cac39787365d5a147ce6e1ad923ac7b694fc064`.
Hatshepsut reached its real Sand Canyon link at VBlank 96,604. Its lowest
sampled gameplay headroom was 4,592 KiB in front of the exit door near
`x=0.1, y=34.0, z=-446.2`.
Sand Canyon reached the Tomb of Ramses link at VBlank 145,560. Its lowest
sampled gameplay headroom was 4,068 KiB at the upper gallery door near
`x=-38.1, y=-9.8, z=-70.0`.
Tomb of Ramses reached the real Valley of the Kings link at VBlank 374,216
in the same session. Its lowest sampled gameplay headroom was 1,680 KiB
at the exit near `x=146.0, y=80.0, z=-517.4`.

At the Tomb → Valley link, 51 model stock entries totaling 1,454,065 B
remained after unused stock was released. The stock weapon cleanup then
released 587,200 B. Valley reached its first gameplay frame at VBlank
396,210, 366.6 emulated seconds after the link, with at least 1,680 KiB
of sampled heap growth margin during the load. After the briefing,
the first minute kept 1,388 KiB of sampled gameplay headroom, with the
minimum near `x=-43.5, y=-88.0, z=232.5` in the opening. The earlier
53-model carry state remains unverified in this run.

The same session completed Valley's ankh objectives and final fight.
The lowest sampled gameplay headroom was 416 KiB during the failed
pendulum crossing near `x=-267.3, y=-110.8, z=-612.4`. The fall started
the river camera at VBlank 556,276 and opened the statistics screen at
556,413. Renderer cleanup released 535,944 B of live allocations.
The statistics phase reached `0x8cfb1000`, with 252 KiB of heap growth
remaining, and the real Oasis link fired at VBlank 557,392 on stock RAM.
This clears the continuous campaign's river statistics checkpoint.
The fall took the normal Oasis exit and bypassed Moon Mountains.
Oasis reached gameplay at VBlank 574,909, 292.0 emulated seconds after
the link. The first minute after its briefing kept 252 KiB of sampled
heap growth margin while the player swam out and moved inland.
Oasis reached the real Dunes link at VBlank 626,544. All 2,288 sampled
gameplay readings, from the initial pool through the last arena, were
at the same heap break of `0x8cfb1000` (252 KiB below the stock ceiling).

Dunes reached gameplay at VBlank 641,977, 257.2 emulated seconds after
the link. The campaign is paused in Dunes' final courtyard at
`x=57.3, y=0.0, z=-248.8`, facing the raised Beast on the east wall.
The first courtyard gate and its preceding fight were cleared. At the
pause, the second gate was still locked. The lowest sampled headroom
through this checkpoint was 252 KiB. The Flycast process is suspended
in place on the same disc so the route can resume. Moon Mountains was
attempted separately from a staged stock 16 MiB Valley session and its
physical exit was not reached.

A separate Valley route rehearsal on the same disc collected the rocket
launcher and approached the pendulum after using the built-in starting
markers. The player fell into the river. With the stock allocator ceiling,
the statistics screen finished and the real Oasis link fired at VBlank
52,520. Oasis reached gameplay at 69,741 and kept 1,624 KiB of sampled
headroom in the first minute after the briefing. The secret Moon Mountains
link remains to be qualified.

## Tommy Gun and minigun stress before the Tomb exit

Both cases started Tomb on Normal in stock 16 MiB Flycast, used `please god`
and ghost flight to approach the exit ramp, and restored normal collision
before the finish trigger. At the ramp, `please giveall` and controller weapon
switches equipped the Tommy Gun and then the minigun. The discs used the same
ELF and game assets. The candidate added `03_TombOfRamses weaponcachepressure`
to `DCLEVELS.TXT`. The ghost setup and encounter timing differed between runs.

| Tomb exit stress | Existing settings | Tomb cache sweep |
| --- | ---: | ---: |
| Lowest sampled margin in controllable Tomb gameplay | 324 KiB | 628 KiB |
| Margin at stats or before the world link | 140 KiB | 688 KiB |
| Real Tomb → Valley world link | Failed before the link | Reached |
| Valley opening fight on stock 16 MiB | — | Passed with 628 KiB minimum sampled headroom |

The control requested a break of `0x8cff7000` from `0x8cfdd000`, exceeding
the stock ceiling by 28 KiB. The candidate's four in-level sweeps separately
reclaimed 427,968 B, 245,736 B, 178,624 B and 2,920 B of live heap. It reached
the real Valley link at VBlank 62,080. The existing transition cleanup freed a
further 115,992 B of inactive weapon stock, 1,152,936 B of GLdc scratch and
1,841,416 B of renderer scratch. The candidate's CDI SHA-256 is
`eab067a65e95e96c71fa006cf95c4e8efbacc5762ba2f446836440ce501c7f58`.

Valley completed its world preparation, reloaded the minigun, and saved to
VMU A1. The candidate then followed the opening controller route to
approximately `x=-36, z=90` and ran for more than a minute in gameplay. The
synthetic replay held 37 models after ordinary old-world stock cleanup. It
tests the heavy weapons and exit camera failure separately from the 53-model
state carried by the earlier continuous Normal campaign.
