# `reusebrushclip`: skip repeated work in brush collision (Claude, 2026-12-05)

Branch `dreamcast-collision`, on top of `dreamcast-merged` c8bdf7f. Default off.
Not built for the Dreamcast or measured yet: compiled on a PC only (x86 g++ 13,
`PLATFORM_DREAMCAST` defined, real Ecc-generated entity headers).

## Why

Codex's Karnak budget (`flycast-karnak-world-collision.md`, `-b652-collision-compiler-flags.md`
on dreamcast-memory-16mb): world collision 27.4 ms/frame, brushes 21.5, zoning sectors 8.8,
projection and sphere preparation 5.3. Busy window: 4,048 mover visits, 14,451 move
attempts, 16,338 world clips.

`CClipMove::ClipMoveToBrushes` walks the active sectors. For **every sector** it calls
`GetPositionsOfEntity` and `PrepareProjectionsAndSpheres` for the sector's brush. Zoning
sectors near an entity almost all belong to the same world brush, and a non-zoning
brush adds all of its sectors, so the same projections are rebuilt many times per clip.

`ClipToZoningSector` walks the entity's whole near-polygon cache once **per zoning
sector**, loading each polygon (big struct, a cache miss on the SH-4) only to compare
its sector pointer.

## What the switch does

1. Remembers the static brush the current projections were made for
   (`cm_penProjectedBrush`). The next sector of that same brush skips
   `GetPositionsOfEntity` + `PrepareProjectionsAndSpheres`. Any other projection
   (terrain, models) clears the mark inside `PrepareProjectionsAndSpheres`.
   Movable brushes (`EPF_MOVABLE`: doors, lifts) always take the full path, because
   their `GetPositionsOfEntity` can add movers.
2. Reads the sector of each cached near polygon once per clip into a 1024-entry
   static array (4 KiB BSS); each zoning sector scan compares those and only loads
   polygons in that sector. More than 1024 cached polygons: the old path.

Why the results stay bit-identical: inside one clip, nothing moves. Pass events are
queued (`SendEvent`), the moving entity's start and end are fixed in the constructor,
and a static brush's placement can't change, so a rebuilt projection would come out
with the same floats. The order of `ClipMoveToBrushPolygon` calls and of portal
enrollment doesn't change, so ties in `cm_fMovementFraction` (strict `<`) resolve
the same way. One `CClipMove` is used for exactly one `ClipMove` (MovableEntity.es).

## To measure (Codex's warm Karnak checkpoint, stock 16 MiB)

- Off / on / off from the same checkpoint, probes on and off. Report game ms/frame,
  world clip, brushes, zoning, projection ms/frame, FPS, heap headroom.
- Must match exactly: mover passes, visits, move attempts, world clips (same counts
  as the off arm), player state per tick, entity health signatures.
- Worth logging once: largest near-polygon cache count seen (is 1024 enough?), and
  average active sectors and distinct brushes per clip (how much step 1 can save).
