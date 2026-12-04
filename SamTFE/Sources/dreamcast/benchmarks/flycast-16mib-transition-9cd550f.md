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

## Load-time experiment

A Karnak cold-start pair used an identical ELF, disc recipe and asset payloads.
The test repacked 351 `.mdl` entries in `1_00c.gro` as ZIP stored, verified all
entry names, CRCs and uncompressed sizes, and increased the archive by
17,156,759 bytes. From `Starting session` to the first loaded frame, the pair
measured 26,788 versus 25,849 emulated VBlanks (446.5 versus 430.8 seconds at
60 Hz). Most of the 15.7-second improvement was in `loading entities`.
The experiment kept the same frame conversion and compaction at runtime.
The production disc recipe keeps the compressed archive.

## Dreamcast level-start save

The original Dreamcast build tried to write `QuickSave000000.sav` under
`/ram/SaveGame` at level start and logged the missing directory. The updated
build skips that desktop autosave on Dreamcast. Karnak still wrote the
two-block `SSAMTFE.SAV` checkpoint to VMU A1 successfully.
