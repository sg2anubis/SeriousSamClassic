# Karnak disc reads on stock 16 MiB

This trial uses the inclusive and deeper-wait profiler from `d0974ca`
and whole-sector reads from `cdbe641`. `logreads` runs after the first
gameplay frame. It records elapsed time for each VFS open and read,
including the bytes requested and returned for reads. A read of an
archive names both the physical GRO and, when available, its member.
An opened archive is joined to its member by file descriptor.

The GD-ROM column measures time inside `cdrom_read_sectors_ex`. It
includes polling, transfer and scheduling and is part of the VFS call's
elapsed time. The profiler separately estimates the portion of the
sampled game-thread time blocked in GD-ROM wait chains. The per-operation
timers stop before the individual record is written to serial. The
sampling profiler still runs while records are formatted and queued.

## Replay setup

The Flycast run used stock 16 MiB, fast GD-ROM loading, the campaign RAM
settings, Normal, `please god`, `please giveall`, `profile`,
`brushstrips`, and `directbrushes`. `inlinebrushbounds` stayed off.
The disc used the same VQ/PAL8 archive as the previous fight. The CDI
SHA-256 was
`2d3249030328508b1b57d119378e1a084e759cfcd5e92f3ebb0135e3c83326aa`.

Flycast save states contain the old executable's code and addresses.
The replay recreated the previous checkpoint at the end of input 18
using the new build and the same input tape. Both variants restored this
one checkpoint and held fire from the fixed view for 2,400 VBlanks.
The harness switched the sector path in guest RAM immediately after
restore. Boot and level loading used `nodiscsectors` to reproduce the
original input route. With the switch off, newly opened loose disc
files use normal stdio buffering, compressed input uses 1 KiB refills,
and the VFS reader uses the original KallistiOS call. The whole-sector
run enables all three parts of `cdbe641` for newly opened assets.

## What the fight reads

Before the fixed-view checkpoint, the original route issued 1,822 VFS
reads and returned 1,865,728 bytes. Its 931 sector commands took 13.64 s
inside GD-ROM routines. In this section of the route, all successful
asset opens and reads resolved to 42 members of `/cd/1_00c.gro`.
There were also 42 failed loose-file probes. The two launcher body
textures accounted for 6.65 s, or 49% of the measured GD-ROM time.

| Member of `1_00c.gro` | Opens | VFS reads | Returned bytes | Sector commands | GD-ROM ms |
| --- | ---: | ---: | ---: | ---: | ---: |
| `Models/Weapons/RocketLauncher/Body.tex` | 1 | 469 | 480,256 | 235 | 3,632.6 |
| `Models/Weapons/GrenadeLauncher/Body.tex` | 1 | 391 | 400,384 | 197 | 3,012.6 |
| `Models/Weapons/GrenadeLauncher/MovingPipe.tex` | 1 | 124 | 126,976 | 61 | 940.6 |
| `Models/Weapons/RocketLauncher/RotatingPart.tex` | 1 | 84 | 86,016 | 41 | 621.3 |
| `Models/Weapons/RocketLauncher/Sounds/_Fire.wav` | 1 | 58 | 59,392 | 30 | 422.3 |
| `Models/Enemies/Scorpman/Sounds/Idle.wav` | 1 | 49 | 50,176 | 25 | 362.1 |
| `Sounds/Weapons/RocketFly.wav` | 1 | 46 | 47,104 | 24 | 336.1 |
| `Models/Weapons/GrenadeLauncher/Grenade/Grenade.tex` | 1 | 46 | 47,104 | 23 | 334.0 |
| `Models/Enemies/Scorpman/Sounds/Death.wav` | 1 | 36 | 36,864 | 19 | 273.6 |
| `Models/Weapons/GrenadeLauncher/Body.mdl` | 1 | 34 | 34,816 | 18 | 245.1 |

The deep stack output for VBlanks 34,328–36,124 traced the bulk of
disc-related wait samples through
`cdrom_poll ← __wrap_cdrom_read_sectors_ex ← bread_cache ← iso_read ←
__wrap_fs_read ← …`. It recorded 5,187 disc-related wait samples
out of 7,752 (66.9%). In the same window, the trace timed 10.82 s
inside GD-ROM calls (36% of elapsed time). The profiler sampled more
frequently while the game thread was blocked, so use the direct
timers for elapsed-time estimates and the wait chains for attribution.
This window contains the first use of both launchers and more disc
work than the 18.5% window in the earlier report.

### The previous checkpoint is already warm

The first traced, 40-second control restore after input 18 produced
zero file opens and zero reads. To control for serial overhead, a
separate replay from this checkpoint disabled `logreads` and ran both
sector modes for one minute each. In each mode the matched 30-second
profiler window had 3,658 samples and **zero GD-ROM wait samples**.
The larger reads happened earlier on the same tape. A comparison of
those reads therefore needs a checkpoint from before the first input.

## Whole-sector comparison from before the first input

Both variants restored a second checkpoint after the briefing and
cheats, before any fight input. The runner replayed all 44 controller
actions in the same order and measured 75 seconds in each mode.
Both runs opened the same 44 archive members exactly once and attempted
the same 44 failed loose-file probes. The shorter stalls changed when
simulation and input met, so positions and game sequences diverged
later in the replay. File-path matching gives a comparison of the same
assets even where the overall fight state diverged.

| 75-second replay total | Original reads | Whole sectors |
| --- | ---: | ---: |
| Successful asset opens | 44 | 44 |
| VFS read calls | 1,836 | 685 |
| Bytes returned by VFS | 1,880,064 | 2,055,603 |
| GD-ROM sector commands | 938 | 241 |
| Sectors requested | 938 | 1,025 |
| GD-ROM time | 13.724 s | 2.880 s |
| Total time in VFS open/read calls | 13.758 s | 2.889 s |

Whole-sector reads cut the number of drive commands by 74% and
measured GD-ROM time by 79%. The larger refills returned 175,539
additional bytes at the VFS boundary. The byte totals include refills
and read-ahead and do not measure uncompressed asset sizes.

| Archive member | Original reads / GD-ROM ms | Whole-sector reads / GD-ROM ms |
| --- | ---: | ---: |
| `Models/Weapons/RocketLauncher/Body.tex` | 469 / 3,630.9 | 42 / 285.6 |
| `Models/Weapons/GrenadeLauncher/Body.tex` | 391 / 3,015.0 | 37 / 222.6 |
| `Models/Weapons/GrenadeLauncher/MovingPipe.tex` | 124 / 939.5 | 20 / 79.6 |
| `Models/Weapons/RocketLauncher/RotatingPart.tex` | 84 / 621.5 | 18 / 64.5 |
| `Models/Enemies/Scorpman/Sounds/Idle.wav` | 49 / 358.9 | 24 / 351.0 |
| `Models/Enemies/Scorpman/Sounds/Death.wav` | 36 / 270.8 | 20 / 277.1 |

The launcher body textures are deflated members. The two listed
Scorpman WAVs are stored members. The switch left their respective
25 and 19 drive commands unchanged in this replay.
The [per-file TSV](flycast-karnak-disc-reads.tsv) includes every
recorded asset and loose-file probe across the approach and both
75-second replay phases.

### Deeper profiler wait chains

| Relative window after restore | Original disc wait samples | Whole-sector disc wait samples |
| --- | ---: | ---: |
| About 13–43 seconds | 5,234 / 7,813 (67.0%) | 610 / 4,737 (12.9%) |
| About 43–73 seconds | 272 / 3,726 (7.3%) | 23 / 4,118 (0.6%) |

In the first complete window, the largest original chain had 4,821
samples through `cdrom_poll ← __wrap_cdrom_read_sectors_ex ← bread_cache ←
iso_read ← __wrap_fs_read`. The largest whole-sector chain had 438
samples through `cdrom_poll ← __wrap_cdrom_read_sectors_ex ← iso_read ←
DCReadFile ← __wrap_fs_read`. The direct sector path shows up in the
trace as reads of up to eight sectors per command. Timing was 10.845 s
versus 1.243 s inside GD-ROM calls in this first full window.

The merged reporting script condenses the displayed chains to three
functions. These longer chains use the raw wait-stack records and the
matching ELF. Some SH-4 symbols still needed demangling with
`sh-elf-c++filt -n` on this toolchain.
