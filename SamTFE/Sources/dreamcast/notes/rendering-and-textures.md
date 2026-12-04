# Notes: faster rendering and smaller textures

Study notes for the next performance steps (December 2026), from other
Dreamcast ports and the Karnak profile
([benchmarks/flycast-karnak-profile-82dccde.md](../benchmarks/flycast-karnak-profile-82dccde.md)).
They are directions to measure, not results.

## 1. How Doom 64 for Dreamcast draws its world

[jnmartin84/doom64-dc](https://github.com/jnmartin84/doom64-dc) (read at
`799ccb9`) doesn't go through OpenGL for the 3D world. Every wall, floor and
sprite goes through one short pipeline in `src/r_phase3.c`:

1. **`init_poly()`** points a polygon's vertices straight at the tail of
   KallistiOS's vertex buffer for the list (`pvr_vertbuf_tail(list)`), with
   room for 5 vertices (a quad that gains one when clipped). A polygon header
   (texture, blending) is written first **only when the render state
   changed** (`global_render_state.context_change`).
2. **`tnl_poly()`** lights the vertices if needed, then transforms each with
   a single `mat_trans_single3_nodivw` (`src/doomdef.h`): camera, model and
   projection were multiplied into one matrix once per frame (`r_main.c`).
3. **`clip_poly()`** clips against the near plane **in place in that
   buffer**, then the perspective divide runs on what is left.
4. **`pvr_vertbuf_written(list, n)`** commits the vertices. Walls go as
   4-vertex strips. There's no intermediate array and no packing step.
5. `src/i_main.c` sets up the PVR with **vertex DMA on**
   (`pvr_init_params_t`, `dma_enabled = 1`), 16-pixel tile bins and
   translucent autosort on: the CPU fills a buffer in RAM and DMA feeds the
   tile accelerator while the CPU carries on. Opaque bump-mapped surfaces are
   sent separately through the store queues (`sq_fast_cpy` to
   `PVR_TA_INPUT`).

### What that means for us

The Karnak fight profile shows GLdc's general-purpose path:
`generateElementsFastPath`, `memcpy_fast`, `glPackHalfFloat`, `glPackNormal`,
`packColour`, `packSubmission`. A **direct brush renderer** in Doom 64's
style would skip all of it for level geometry:

- One combined matrix per frame for world brushes (they're already in world
  space), `mat_trans_single3_nodivw` per vertex.
- Write `pvr_vertex_t` (32 bytes: flags, x, y, z, u, v, argb, oargb) straight
  into the list; a header only when the texture or blend mode changes. Sort
  brush batches by texture so that's rare.
- Near-plane clip only for polygons that cross it (check the vertex `w`
  signs first); everything else goes straight through.
- Keep GLdc for models, effects and the HUD, so the work can be done one
  piece at a time. The brush renderer has to flush in the right order
  relative to GLdc's lists (opaque first, then translucent).

The paired-index trial now in progress is the first step on this road: it
measures how much fewer vertices save. A direct path is the full version.

**Caution on vertex DMA:** Doom 64 reserves 1.5 MB of main RAM for its
translucent vertex buffer and 128 KB for punch-through (`src/doomdef.h`).
We have a few hundred KB to spare in the biggest levels. So start with the
store-queue path (no extra RAM) and only try DMA with a measured,
small buffer.

## 2. Textures: VQ for big ones, palettes for small ones

Each VQ texture carries its **own 2 KB codebook** (256 entries of 2x2 pixels
at 16 bits), on top of 1 byte per 2x2 block. So:

| Size | 16-bit | 8-bit palette | 4-bit palette | VQ |
|---|---:|---:|---:|---:|
| 32x32 | 2 KB | 1 KB + palette | 0.5 KB + palette | 2.25 KB |
| 64x64 | 8 KB | 4 KB + palette | 2 KB + palette | 3 KB |
| 128x128 | 32 KB | 16 KB + palette | 8 KB + palette | 6 KB |
| 256x256 | 128 KB | 64 KB + palette | 32 KB + palette | 18 KB |

(Mipmaps add about a third to every column.)

- **VQ wins from 128x128 up**, and by a lot at 256x256. Below 64x64 it's no
  smaller than 16-bit.
- **Palettes** (`PVR_TXRFMT_PAL8BPP` / `PAL4BPP`) are what Doom 64 uses for
  almost everything. The palette sits in the PVR's palette RAM (1024
  entries shared), not in texture memory. Many Serious Sam textures have few
  colours, so an 8-bit palette often loses nothing; 4-bit suits fonts, HUD
  and flat effect textures. Palette RAM is shared, so group textures by
  palette or give each its own 16-entry bank for 4-bit.
- Both have to be made when the disc is built (`prepare_stock_ram_gro.py`):
  KOS's `utils/pvrtex` makes VQ and palette textures; PyPVR is an
  alternative. Store them twiddled and ready to copy into video RAM, so
  loading skips FilterBitmap / DitherBitmap / twiddling (all in the load
  profile).
- Translucent textures (alpha) need ARGB4444/1555 codebooks or palettes;
  check quality on smoke, fire and glass before converting them.

A sensible first trial: the 20 largest opaque world textures in Karnak as
VQ, the small ones as 8-bit palette; compare video RAM, load time and
screenshots of the same views.

## 3. Other things from the study

- **Serious Engine Vita/Switch** ([fgsfdsfgs/Serious-Engine](https://github.com/fgsfdsfgs/Serious-Engine),
  `psvita` branch): links `Entities`, `EntitiesMP` (TSE) and the
  **`Shaders`** library statically through generated `FakeExports.cpp` tables
  (`STATIC_GAMELIBS`). TSE's SKA models need the Shaders library, so that's
  the pattern to reuse when the Second Encounter port starts. The author
  found dynamic lights to be the biggest speed cost on the Vita, and
  shadow-map precaching a trade of load time against in-game stutter.
- **Serious-Engine-Formats** ([zcaliptium/Serious-Engine-Formats](https://github.com/zcaliptium/Serious-Engine-Formats)):
  Kaitai Struct specs for SE1 `.mdl` and `.wld` (no `.tex`). Useful if world
  geometry is ever pre-converted (strips, sorted batches) when the disc is
  built, to go with a direct brush renderer.
- **LZ4 instead of zlib**: not worth it now. `inflate_fast` was 0.1% of the
  Karnak load profile.

## 4. Model detail (for the optimizing pass)

Enemies look rough because `lowrammodelmips=80` in `DCOPTS.TXT` drops every
model detail level over 80 polygons (weapons excepted, player capped at 200;
`Engine/Models/Model.cpp`), so close-up enemies use their far-away versions:
Walker 601 -> 52 vertices, Headman 467 -> 26, Beast 721 -> 51 (Karnak log).
Options, cheapest first:

1. Per level in `DCLEVELS.TXT`, e.g. `lowrammodelmips=300` for Hatshepsut and
   Sand Canyon (3.8-4.5 MB headroom in the campaign run); keep 80 where
   memory is tight.
2. A separate, higher cap for `Models/Enemies/` (about 200) than for scenery.
   Every kept vertex is stored once per animation frame, so measure per level.
3. Simplify the detailed version when the disc is built (meshoptimizer) and
   write it back as a model mip, using the SE1 `.mdl` spec from
   Serious-Engine-Formats: better shape than the original far-away mips.
4. Once VQ textures are in, raise the texture size limit for enemy skins.
