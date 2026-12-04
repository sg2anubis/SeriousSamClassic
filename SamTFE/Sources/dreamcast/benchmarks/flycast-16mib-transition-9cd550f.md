# Stock 16 MiB Flycast follow-up from `9cd550f`

The SH4 release build used 32-byte GLdc records, a 48 KiB stack and the README
campaign recipe at model limit 80. Flycast reported 16 MiB system RAM, 8 MiB
video RAM and 2 MiB sound RAM. Heap headroom below uses the KallistiOS ceiling
at `0x8cff0000`. Live bytes reclaimed (`mallinfo().uordblks`) and space from
the heap break to the ceiling measure different things.

## Tomb of Ramses to Valley of the Kings

The earlier continuous campaign at `a1acb8a` failed on a 1,024-byte collision
grid allocation during Valley's world preparation. It carried 53 models
(1,591,129 model bytes), and had 4,604,532 live heap bytes immediately after
the previous world's unused stock was freed.

The paired retests booted directly into Tomb on Normal and went through the
original Tomb level-end trigger and stats screen into Valley. Both used
`please god`. The baseline briefly used `please ghost` to recover from route
obstacles. The shadow variant used `please killall` to clear the final combat
waves. The two discs used the same ELF and assets. Only the Valley entry in
`DCLEVELS.TXT` differed. Both runs then used controller input through Valley's
opening fight.

| Stock 16 MiB result | Existing shadows | Valley `flatshadows` |
| --- | ---: | ---: |
| Models after releasing old world stock | 50 | 50 |
| Model data after releasing old world stock | 1,514,248 B | 1,528,156 B |
| Live heap after releasing old world stock | 4,194,340 B | 4,244,884 B |
| Lowest heap headroom through first Valley world frame | 412 KiB | 776 KiB |
| Lowest sampled heap headroom in Valley gameplay | 140 KiB | 612 KiB |

The merged GLdc scratch release ran in both cases. Valley's `flatshadows`
reclaimed another 876,312 live bytes across 15,884 shadow layers. It stores
one baked static light color per affected polygon, so baked shadow detail
coarsens in Valley. The shadow variant finished the opening route with 472 KiB
more sampled gameplay headroom. The incoming inventory and final encounter
timing varied, so the shadow-layer counter is the direct measurement of bytes
reclaimed.

A separate synthetic carry test used `please ghost` to reach the Tomb exit
ramp, restored collision before the exit, and used `please giveall` and two
weapon switches. It held 37 models and 6,049,028 B of live heap after normal
world cleanup. The old world had rendered much larger views on this route.
At the actual level change, the weapon-stock sweep freed 431,896 B and GLdc's
existing scratch release freed 1,128,176 B. Valley finished world preparation
but exhausted the heap when its first player frame loaded the minigun and
grew GLdc's list. The allocation needed the break to reach `0x8cff1000`, 4 KiB
beyond the stock ceiling. This loadout exceeds the ordinary route's live heap
even though it retained fewer models.

The next synthetic replay used the same exit and finish sequence with 41
retained models and 6,267,116 B live after regular world cleanup. On this
replay, the new transition weapon sweep freed 793,168 B, GLdc's existing
scratch release freed 1,137,288 B, and clearing the engine renderer's
temporary arrays freed another 1,841,368 B. The renderer rebuilds those arrays
for the incoming map. The heap break can hold its high-water address while
the freed blocks are available for reuse.

The replay with the renderer cleanup completed Valley's world preparation
with 560 KiB of heap ceiling margin. After entity state and dictionary
release, the allocator reported 2,331,312 B free inside the heap. Valley
loaded the minigun, saved its checkpoint to VMU A1 and reached the end of
the opening combat route. Its lowest sampled gameplay headroom was 500 KiB
at spawn. The final disc used the compressed campaign archive and the
repository's `DCLEVELS.TXT`. The CDI SHA-256 was
`66e39ed43089e8edc53aeaa1bc0622fe0f3ad77fdf2001c8553105de0d6844ff`.

A separate stress run loaded the Tommy Gun and minigun in Tomb before the
ending camera and stopped in that camera before the world link. Its reported
request would have raised the break to `0x8d001000`. These focused replays
cover the real Tomb exit and Valley opening with different incoming stock.
The original 53-model continuous campaign state still needs a matching replay.

## Hatshepsut smoke test

The final disc also started a fresh Normal game at Hatshepsut on stock 16 MiB.
It played for more than two minutes using the opening controller replay,
with at least 5,164 KiB of sampled headroom. The level-start VMU save succeeded.
The recorded route drifted from its original position, so this check covers
startup and early gameplay.

## Karnak weapon-cache pressure

Both tests booted Karnak directly on Normal with `please god`, `please giveall`
and its existing `flatshadows` setting. The route fired the minigun, rocket
launcher and grenade launcher in the opening westbound corridor, then moved
along the divider to approximately `x=674, z=2080`. The experimental A/B used
the existing `weaponcachepressure` disc switch for the enabled variant.

| Lowest sampled headroom by position | Control | Sweep enabled |
| --- | ---: | ---: |
| `x=732` to `736` | 680 KiB | 692 KiB |
| `x=715` to `732` | 656 KiB | 692 KiB |
| `x=670` to `677` | 520 KiB | 692 KiB |

Two sweeps reclaimed 480,776 B and 182,536 B of live heap at their respective
points. The observed heap ceiling margin improved by 172 KiB in the last
section. The repository's `DCLEVELS.TXT` scopes the setting to Karnak. Selecting
an evicted weapon can reload its assets.

The follow-up disc activated the scoped setting through `DCLEVELS.TXT` alone.
It reclaimed 480,840 B and 182,552 B in two sweeps, kept at least 672 KiB of
sampled headroom in its first minute, and continued past the divider and the
next double doors into the first yard (`x≈620, z≈2016`).
Switching back to the rocket launcher and firing in the yard brought the
sampled margin down to 628 KiB. The console stayed in gameplay.

## GLdc drawing experiment

A fast path skipped software scissor clipping for triangles that were fully
inside or entirely past one clip edge. A host test compared 200,000 triangles
with the existing clipper and matched its output byte for byte. Both Flycast
discs loaded Karnak and handled the same weapon switch route. At an identical
stationary camera, three comparable GLdc timings were 17.8, 17.6 and 17.5 ms
on both discs, with roughly 70–75 calls and 6,800–7,000 vertices per frame.
The first window after `giveall` was faster with the patch, while the steady
samples showed no repeatable improvement. The source keeps the existing clipper.

## Load-time experiments

A Karnak cold-start pair used an identical ELF, disc recipe and asset payloads.
The test repacked 351 `.mdl` entries in `1_00c.gro` as ZIP stored, verified all
entry names, CRCs and uncompressed sizes, and increased the archive by
17,156,759 bytes. From `Starting session` to the first loaded frame, the pair
measured 26,788 versus 25,849 emulated VBlanks (446.5 versus 430.8 seconds at
60 Hz). Most of the 15.7-second improvement was in `loading entities`.
The stored-model experiment kept the same frame conversion and compaction
at runtime.

A second disc converted 155 current-format non-weapon model frame arrays
before packing and kept ZIP compression. It used the Dreamcast renderer's
16,384-entry Gouraud normal table, the same coordinate shift and the matching
stretch. The new archive was 10,225,251 bytes smaller. Level-specific mip
selection, vertex compaction and frame sharing still happened at load time.

| Stock 16 MiB Karnak load | VBlanks | Seconds at 60 Hz |
| --- | ---: | ---: |
| Existing campaign archive | 26,788 | 446.5 |
| 351 model entries stored uncompressed | 25,849 | 430.8 |
| 155 model frame arrays converted during disc preparation | 22,887 | 381.5 |

The preconverted case saved 65.0 seconds (14.6%) and played through the
opening corridor with the minigun, rocket launcher and grenade launcher.
The archive tool's `--model-frames-8bit` option produced the same entry names,
CRCs, sizes and compression methods as the tested disc archive. Its default
output matched the previous tool byte for byte on the campaign's `SE1_10b.gro`.
`model_normals_8bit.bin` holds `aubGouraudConv` from the tested SH4 build's
`PrepareTables()` routine (SHA-256
`a7972d113dc01652e6bf131c5001bfc4eb7539f959329dc145db06f29c295a90`).

## Dreamcast level-start save

The original Dreamcast build tried to write `QuickSave000000.sav` under
`/ram/SaveGame` at level start and logged the missing directory. The updated
build skips that desktop autosave on Dreamcast. Karnak still wrote the
two-block `SSAMTFE.SAV` checkpoint to VMU A1 successfully.
