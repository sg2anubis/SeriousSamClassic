# NewRenderer (hosted mode)

NewRenderer draws a level's static world on the Dreamcast PowerVR. With
`newrenderer` in DCOPTS.TXT, the engine hands it each frame's camera and
draws everything else itself (see `Engine/Graphics/Dreamcast/DCNewRenderer.cpp`).

- `core/`: the platform-neutral renderer (C11)
- `dc/rb_dc.c`: the PowerVR backend
- `tools/`: makes a level's hosted file, `<level>.dch`

A level is drawn by NewRenderer only when its `.dch` sits next to its `.wld`
in the data folder (for example `Levels/01_Hatshepsut.dch`); other levels
are drawn by the engine as before.

## Making a level's .dch

Python 3, plus `pvrtex` from KallistiOS (`tools/pack_dc.py` looks for it in
`D:\DreamSDK\opt\toolchains\dc\kos\utils\pvrtex`). From `tools/`:

    py -3 convert.py <data folder> "Levels\01_Hatshepsut.wld" out/hatshepsut
    set PVS_SKIP=1
    py -3 pack_dc.py out/hatshepsut.lvl out/hatshepsut.dcl --sectors out/hatshepsut.sec
    py -3 make_hosted.py out/hatshepsut.dcl out/hatshepsut.dch

The data folder holds the game's `.gro` archives (or the files unpacked).

- `convert.py` bakes the lightmaps.
- `pack_dc.py` compresses the textures and cuts the world into clusters, one engine sector each (`--sectors`).
- `make_hosted.py` keeps only what hosted mode draws, plus the table that maps clusters to sectors.

Each frame the engine marks the sectors whose polygons it adds to its scene,
and NewRenderer draws only the clusters of those sectors. That way it shows
exactly what the engine's own portal visibility shows. If the table does not
match the loaded world, the serial log says so and NewRenderer falls back to
the visibility sets (a `.dch` packed without `PVS_SKIP`).
