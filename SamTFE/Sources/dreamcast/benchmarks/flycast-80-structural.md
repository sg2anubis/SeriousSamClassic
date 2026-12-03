# Structural memory changes at the 80-polygon model limit

These Flycast replays use the stock campaign worlds, an 80-polygon model
mip threshold, the 64 KiB game thread stack, the stored Fire02 texture,
and standard entity precache. Each gameplay window lasts 60 seconds.
The heap-break figures include the allocator's free space and are relative
to the stock RAM ceiling. Live heap counts are taken after entity precache.
Expanded RAM was used to measure a complete window after each target failed
in stock RAM.

## Brush plane mapping vectors

The Dreamcast working plane retains the normalized relative U axis and
reconstructs the mapping origin and V axis from the resident plane. This
reduces each working plane from 68 to 44 bytes. A host comparison of 3,024
normal and distance combinations produced byte-for-byte identical vectors.

| Level | Stock RAM, control and trial | Expanded live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Both failed during loading | 163,912 B | +4,796 → +4,636 KiB | +4,796 → +4,636 KiB |
| Karnak | Both failed while creating entities | 137,528 B | +8,360 → +8,224 KiB | +8,544 → +8,408 KiB |
| Luxor | Both failed during loading | 127,696 B | +4,192 → +4,064 KiB | +4,652 → +4,512 KiB |

The expanded runs completed the gameplay window in all three levels.
Replay identifiers use the prefix `campaign-NN-` and the profiles
`mips80-structural-control` and `mips80-plane-relative-axis`.

## Texture state records

Dreamcast texture state records shrink from 20 to 8 bytes. The stored
types cover every filter, anisotropy and wrap value used by GLdc. The
compiler checks the new size. This comparison adds the texture state
change to the brush plane change above.

| Level | Stock RAM | Additional live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Failed during loading | 91,784 B | +4,636 → +4,544 KiB | +4,636 → +4,544 KiB |
| Karnak | Failed while creating entities | 90,312 B | +8,224 → +8,136 KiB | +8,408 → +8,320 KiB |
| Luxor | Failed during loading | 77,896 B | +4,064 → +3,988 KiB | +4,512 → +4,448 KiB |

All three expanded runs completed 60 seconds. The new replay profile is
`mips80-plane-axis-texparams`.

## Model patch descriptors

A stock asset scan found 34 of 355 models with the current patch format
contained any nondefault patch metadata. Dreamcast models now allocate the
32 patch descriptors when they first encounter meaningful metadata.
The loader takes the same approach for legacy assets and retains the on-disc
format when writing either populated or empty descriptors.

| Level | Stock RAM | Additional live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Failed during entity loading | 217,176 B | +4,544 → +4,332 KiB | +4,544 → +4,332 KiB |
| Karnak | Failed while creating entities | 288,632 B | +8,136 → +7,848 KiB | +8,320 → +8,040 KiB |
| Luxor | Failed during entity precache | 274,688 B | +3,988 → +3,720 KiB | +4,448 → +4,180 KiB |

The expanded runs with `mips80-structural-model-patches` completed 60 seconds
in all three levels. The cumulative live heap savings were 472,872 B in
Valley of the Kings, 516,472 B in Karnak and 480,280 B in Luxor.

One stock 16 MiB diagnostic added `nomodelpreload` and deferred entity precache
to the cumulative build. Valley of the Kings hit a 204 KiB heap extension
during the later part of loading. Karnak hit an 8 KiB heap extension during
entity loading. These requests measure allocator growth at the point of failure.
The remaining peaks in the table show the total gap for the standard policy.

## Stock RAM regression checks after the three changes

Each previously passing level ran once in 16 MiB. Each reached the end of
the first 60-second gameplay window. Alley of the Sphinxes used deferred
precache and `nomodelpreload`. The other levels used the standard policy.
The values show headroom to the nominal RAM limit. KallistiOS also
reserves 64 KiB for the kernel stack at the top of RAM.

| Level | Loading headroom | Gameplay headroom |
| --- | ---: | ---: |
| Hatshepsut | 1,736 KiB | 1,700 KiB |
| Sand Canyon | 1,132 KiB | 1,100 KiB |
| Moon Mountains | 2,768 KiB | 2,768 KiB |
| Oasis | 1,416 KiB | 1,316 KiB |
| Dunes | 3,388 KiB | 3,324 KiB |
| Suburbs | 3,676 KiB | 3,676 KiB |
| Sewers | 4,280 KiB | 4,280 KiB |
| Alley of the Sphinxes | 932 KiB | 760 KiB |

The disc uses `smallglimmediate`, `uploadonlyshadows`, `compactrainmaps`,
`compactnetricsa`, `lowrammodelmips=80`, `smallgllists`, `lazyeffectframes`,
`streamaica`, `streamtexframes` and `shareglblocks`.

## Shared BSP leaves

Each loaded Dreamcast BSP tree stores its split nodes and shares two leaf
objects for the inside and outside classifications. A 32-bit host check
loaded, wrote and reloaded 6,478 BSP chunks from the supplied worlds.
Every branch plane, branch tag and leaf classification matched.

| Level | Additional live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 362,688 B | +4,332 → +3,984 KiB | +4,332 → +3,984 KiB |
| Karnak | 260,456 B | +7,848 → +7,608 KiB | +8,040 → +7,800 KiB |
| Luxor | 113,768 B | +3,720 → +3,612 KiB | +4,180 → +4,076 KiB |

All three `mips80-bsp-shared-leaves` replays failed while loading under
stock RAM and completed the gameplay window under expanded RAM.

## Shared brush texture references

Dreamcast brush layers share a texture object when the texture and its
animation state match exactly. Empty layers retain a null reference.
Field brushes keep a private texture object for the renderer to update.
A 32-bit host test exercised 10,000 references with overlapping lifetimes
and verified animation state, field texture replacement and release.

| Level | Stock RAM | Additional live heap saved | Loading peak, control → trial | Gameplay peak, control → trial |
| --- | --- | ---: | ---: | ---: |
| Valley of the Kings | Failed while preparing the world | 447,144 B | +3,984 → +3,548 KiB | +3,984 → +3,548 KiB |
| Karnak | Failed while creating entities | 432,224 B | +7,608 → +7,188 KiB | +7,800 → +7,372 KiB |
| Luxor | Failed during entity precache | 372,040 B | +3,612 → +3,252 KiB | +4,076 → +3,724 KiB |

All three expanded runs completed the minute in
`mips80-brush-texture-refs`. The cumulative live heap savings over the
original control are 1,282,704 B in Valley of the Kings, 1,209,152 B in
Karnak and 966,088 B in Luxor.

The cumulative 16 MiB replay for Sacred Yards loaded the world and failed
before controllable gameplay while extending the heap by 76 KiB. The
Great Pyramid stopped in precache on an 88 KiB heap extension.

### Tomb of Ramses and Metropolis on stock RAM

Replay `campaign-03-mips80-brush-texture-refs-deferred-16` completed
the first 60 seconds of controller playback. It used the cumulative
structural changes, stored Fire02, the 80-polygon threshold,
`nomodelpreload` and deferred precache. Loading peaked 560 KiB below
the nominal stock ceiling and gameplay peaked 224 KiB below it.
The three GLdc lists reached 212,992 bytes opaque, 8,192 bytes punch
through and 270,336 bytes translucent.

Metropolis also completed 60 seconds with the same disc and policy in
`campaign-10-mips80-brush-texture-refs-deferred-16`. Loading peaked
652 KiB below the nominal ceiling and gameplay peaked 616 KiB below it.
Both replays used stock 16 MiB throughout.

### Luxor with deferred precache

With `nomodelpreload` and deferred entity precache on the cumulative
build, stock RAM reached the initial world frames and stopped on the
134,568-byte first-person shotgun animation allocation. In the expanded
run the policy lowered live heap after setup by 3,527,360 B and lowered
the full gameplay peak by 516 KiB. The run still peaked 3,208 KiB above
the nominal stock ceiling after cold assets began loading.

Storing just `Models/Weapons/SingleShotgun/SingleShotgun.mdl` in the
archive let the stock run allocate that animation with its original
precision. It next stopped on a 23,496-byte ZIP read buffer. The allocator
caller resolves to `CTFileStream::Open_t`. The matching archive entry
size is `Models/Weapons/SingleShotgun/Slider.mdl`. Both runs stopped before
controllable gameplay.

### Interrupted dictionary reads

Stream teardown now releases preloaded texture and model references when
a load exits before the dictionary is finished. A host test injected a
failed seek and verified that teardown released all three owned references
once. Successful dictionary reads already released these references, so
this change targets recovery from an interrupted load.

### Cumulative stock regression batch

All eight levels below completed 60 seconds on 16 MiB after the
shared BSP leaf and brush-texture changes. Values are headroom to the
nominal RAM ceiling. Alley uses deferred precache and
`nomodelpreload`, matching its previous passing test.

| Level | Loading headroom | Gameplay headroom |
| --- | ---: | ---: |
| Hatshepsut | 2,068 KiB | 2,008 KiB |
| Sand Canyon | 2,060 KiB | 2,044 KiB |
| Moon Mountains | 3,352 KiB | 3,352 KiB |
| Oasis | 1,884 KiB | 1,776 KiB |
| Dunes | 3,796 KiB | 3,728 KiB |
| Suburbs | 3,860 KiB | 3,860 KiB |
| Sewers | 4,484 KiB | 4,480 KiB |
| Alley of the Sphinxes | 1,128 KiB | 964 KiB |

### Sacred Yards and The Great Pyramid

The cumulative 80-polygon standard-precache replays completed 60 seconds
with expanded RAM. Peak distances below are relative to the nominal
16 MiB ceiling. GLdc capacities are opaque, punch-through and
translucent at the gameplay peak.

| Level | Expanded loading peak | Expanded gameplay peak | GLdc list capacities |
| --- | ---: | ---: | --- |
| Sacred Yards | +872 KiB | +916 KiB | 262,144 / 32,768 / 155,648 B |
| The Great Pyramid | +1,216 KiB | +1,264 KiB | 303,104 / 8,192 / 196,608 B |

With deferred precache and `nomodelpreload` on stock RAM, Sacred
Yards reached 44.1 seconds of gameplay before a 26,048-byte allocation
failed. The observed heap reached 76 KiB below nominal RAM at that
point, leaving 12 KiB to the KallistiOS heap boundary.

### Shadow layer allocation pages

Shadow layers keep stable addresses in 4 KiB allocation pages.
The allocator reuses vacant slots and frees a page when its last layer
is deleted. The pool retains the original layer order and masks, and
the existing reader and shadow calculations use the pooled objects.
A 32-bit host check exercised 28,283 simultaneously
live layers and 250,000 allocations and deletions. Teardown returned
every page.

The expanded-RAM control and trial both used normal precache and the
80-polygon threshold. The peak columns use the stock KallistiOS heap
boundary, which is 64 KiB below nominal stock RAM.

| Level | Live heap saved after world state | Expanded loading peak, control to trial | Expanded gameplay peak, control to trial |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 54,320 B | +3,548 to +3,496 KiB | +3,548 to +3,496 KiB |
| Karnak | 94,256 B | +7,188 to +7,108 KiB | +7,372 to +7,280 KiB |
| Luxor | 56,664 B | +3,252 to +3,200 KiB | +3,724 to +3,652 KiB |

The corresponding 16 MiB runs still stopped during loading. With
deferred precache on stock RAM, the pool also saved 15,656 B after
world state in Sacred Yards and 16,952 B in The Great Pyramid.
Both deferred replays stopped when a 26,048-byte brush projection
block failed to allocate.

### Lazy model state and smaller brush projection blocks

Loaded model entities allocate their shading cache when the renderer
first needs it. Compared with the shadow-layer pool alone, this freed
70,336 B after world setup in Sacred Yards and 125,184 B in The Great
Pyramid. The pool and lazy shading together freed 186,504 B at the
same milestone in Luxor.

Auxiliary reflection, specular and bump slots now store an animation
object only when they have texture data or nondefault serialized
animation state. A matched Luxor trial saved another 184,240 B at the
world setup milestone. It reached the 198,144-byte model allocation
after loading the 134,568-byte shotgun animation. A 32-bit host
check exercised empty and populated slots, saved animation states,
copying and reference release.

With deferred entity precache, inventory updates now let the existing
component lookup load weapon assets on demand. On the Luxor debug
build this reached first-scene drawing, where an 8,224-byte GLdc
polygon block failed to allocate. This profile can move asset I/O
to the first equip or shot. Normal entity precache warms
weapon components through the existing path.

The stock-RAM replays below combined these changes with four-entry
brush projection blocks and a CMake Release build. The brush block
payload went from 26,048 to 6,512 bytes. Release reduced the loaded
text section by 191,148 bytes with the same data and BSS sizes.
The disc's `Scripts/Game_startup.ini` sets `gam_iPrecachePolicy = 0;`
and its options include `nomodelpreload` and `lowrammodelmips=80`.

| Level | Outcome at 16 MiB | Loading headroom to KOS | Gameplay headroom to KOS | GLdc list capacities at gameplay peak |
| --- | --- | ---: | ---: | --- |
| Sacred Yards | Completed 60 seconds | 1,860 KiB | 1,424 KiB | 253,952 / 16,384 / 204,800 B |
| The Great Pyramid | Completed 60 seconds | 1,992 KiB | 1,964 KiB | 303,104 / 8,192 / 221,184 B |

Both reached 100% simulation speed during the replay. The loading
phase includes briefing and initial scene setup. Capacities are listed
as opaque, punch-through and translucent. Replay names end in
`mips80-memory-release-small-projections-16`. Both levels used stock
RAM throughout.

### Luxor weapon precache comparison

Both expanded-RAM runs below completed 60 seconds with the same
deferred policy and asset files. The trial changes when player
weapon components load. Peak distances use the KallistiOS stock
heap boundary.

| Luxor profile | Expanded loading peak | Expanded gameplay peak |
| --- | ---: | ---: |
| Lazy shading and optional texture slots | +2,496 KiB | +3,048 KiB |
| Also defer inventory component loads | +280 KiB | +624 KiB |

Deferring weapon components lowered the loading peak by 2,216 KiB
and the gameplay peak by 2,424 KiB. Both runs had 245,760 / 8,192 /
163,840 bytes of GLdc list capacity at the gameplay peak. In the
stock Release replay, Luxor reached the NETRICSA briefing, hit the
KallistiOS boundary on a 4 KiB heap extension, and rebooted before
movement.

The stock Release replay for Valley of the Kings completed entity
loading and stopped on a 196,608-byte collision-grid growth request
while preparing the world. Karnak stopped on a 20,500-byte model
polygon allocation during entity loading.

### Allocate lightmap draw state on demand

Each Dreamcast brush shadow map is now 100 bytes, down from 136.
The renderer acquires a 40-byte draw record when it prepares a
lightmap and releases the record with that lightmap's cache.
This record holds upload state, texture names, and the last draw time.

| Level | Live heap saved before dictionary preload | 16 MiB replay | Expanded loading peak | Expanded gameplay peak |
| --- | ---: | --- | ---: | ---: |
| Valley of the Kings | 269,216 B | Loaded the world and ran out of heap before movement | +1,808 KiB | +1,808 KiB |
| Karnak | 259,648 B | Advanced past the previous polygon allocation and stopped on a 32 KiB ZIP read window | +3,636 KiB | +3,804 KiB |

Both expanded runs completed 60 seconds. The table uses the stock
KallistiOS heap boundary and the Release profile with deferred
precaching at the 80-polygon threshold.

### Remove overlap in collision and view scratch storage

The collision grid grows with stable 1,024-record blocks. A host
check matched 40,000 allocations and releases against the original
index order. In a matched 16 MiB Valley of the Kings run, the heap
break after world setup dropped by 244 KiB and live heap fell by
7,432 B. The grid finished building and the first scene still ran
out of RAM before movement.

The Dreamcast model polygon uses 24 bytes, down from 28. The mask
renderer stores its three visibility values and clip flag in one
byte each. Model data and the file format carry the same geometry
and material values.

The deferred model loader uses an 8 KiB ZIP read window for model
files. This saves 24 KiB per large deflated model window or 8 KiB
per large stored model window. Karnak got farther through entity
loading and stopped at another 32 KiB ZIP window, outside the path
that uses the smaller model window.

The projected-vertex buffer shares its screen-X slot with the
temporary clip distance before screen projection. The SH4 record
shrank from 28 to 24 bytes. In Luxor this avoids the previous
35,840-byte request for room for 1,280 vertices. The next stock
replay got through NETRICSA and reached 8.3 emulated seconds of
gameplay, where a 75,780-byte screen-polygon block failed to grow.

### Stock Release regression batch

The Release build from the small-projection-block batch rechecked
the earlier passing levels once, at 16 MiB. Each completed 60
seconds. Tomb of Ramses, Metropolis and Alley of the Sphinxes used
deferred precache and `nomodelpreload`. The other rechecks below
used standard precache. The separate Sacred Yards and Great
Pyramid replays above complete the twelve passing levels.

| Level | Loading headroom to KOS | Gameplay headroom to KOS |
| --- | ---: | ---: |
| Hatshepsut | 2,368 KiB | 2,308 KiB |
| Sand Canyon | 2,308 KiB | 2,260 KiB |
| Tomb of Ramses | 1,360 KiB | 1,084 KiB |
| Moon Mountains | 3,584 KiB | 3,584 KiB |
| Oasis | 2,144 KiB | 2,028 KiB |
| Dunes | 4,004 KiB | 3,916 KiB |
| Suburbs | 4,060 KiB | 4,060 KiB |
| Sewers | 4,704 KiB | 4,704 KiB |
| Metropolis | 3,048 KiB | 3,036 KiB |
| Alley of the Sphinxes | 3,452 KiB | 3,244 KiB |

### Compact brush edge references

The SH4 brush edge reference uses the low bit of its aligned edge
pointer for direction. The record went from eight bytes to four.
A host check passed 40,000 direction, endpoint, pointer remap
and copy checks.

The Karnak replay saved 147,592 B of live heap before dictionary
preload and advanced to the TothMonkey model while reading
entities. Luxor saved 117,408 B after world setup, closed
NETRICSA, and reached 8.5 emulated seconds of gameplay before
another heap extension failed.

In Karnak, storing only
`Models/Ages/Egypt/Gods/TothMonkey/TothMonkey.mdl` in the archive got
the same executable through that model. The next failure was a
32 KiB read-ahead allocation for
`Models/LightSources/WallTorch01/Torch.tex`. The repacker checked
member contents and CRCs. This result is a loading checkpoint.

The diagnostic discs log the 32 KiB ZIP windows. A shared staging
file carried the verbose switch into some follow-up discs. The
packer now restores the staging options after building each disc.
The comparisons from those discs focus on loading milestones
and heap sizes.

### Smaller screen-polygon allocations and lossless brush coordinates

Dreamcast screen-polygon scratch storage grows in blocks of 64 entries,
down from 256. On SH4 this changes an individual block request from
75,780 to 18,948 bytes. Blocks persist across frames.

Brush vertices and planes store each precise component as a signed
32-bit offset from the existing float coordinate's double bit pattern.
An out-of-range component keeps an exact full-width record. The world
file and collision coordinates retain their original values. A host
check passed 100,000 bit-exact round trips and copies. An asset scan
found no full-width fallback records in the five largest targets.

| Level | Prior live heap before dictionary preload | With compact coordinates | Saved |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 7,506,936 B | 7,287,312 B | 219,624 B |
| Karnak | 8,373,152 B | 8,138,952 B | 234,200 B |
| Luxor | 6,645,984 B | 6,445,928 B | 200,056 B |

These checkpoints precede screen-polygon allocations. The Luxor
replay also saved 200,136 B after entity state and dictionary release.
Both Luxor replays use the 80-polygon model threshold and deferred
precaching. The trial includes both changes above.

| Luxor on 16 MiB | Result | Loading headroom to KOS | Gameplay headroom to KOS | Loading GLdc capacity | Gameplay GLdc capacity |
| --- | --- | ---: | ---: | ---: | ---: |
| Packed edge references | Heap exhausted 8.5 s into gameplay | 304 KiB | 12 KiB | 168/8/144 KiB | 240/8/160 KiB |
| Plus smaller screen blocks and compact coordinates | 60 s completed | 512 KiB | 216 KiB | 168/8/144 KiB | 240/8/160 KiB |

The trial was `campaign-13-mips80-memory-release-precise-brush-residuals-16`.
GLdc capacity is opaque, punch-through and translucent in that order.
No 32 MiB run was needed for the passing trial.

The same executable completed loading in Valley of the Kings and
reached 5.7 seconds of gameplay on 16 MiB. It ran out of heap opening
`Models/Weapons/DoubleShotgun/Barrels.tex`, on a 32 KiB ZIP read window.
Loading and gameplay headroom were 392 KiB and 20 KiB, respectively.
Both peaks had 32/8/32 KiB of GLdc capacity.

Karnak passed the previous model and torch texture failures. It stopped
during entity loading with 4 KiB of heap headroom and 32/8/32 KiB of
GLdc capacity. The last named asset was `Models/Enemies/Woman/Woman.mdl`.
A 56-byte allocation triggered a 4 KiB heap extension at the stock
boundary. The address is shared by multiple array allocations under LTO.

The same build completed 60 seconds on expanded RAM in both levels.
These peaks are measured above the stock KallistiOS heap boundary.

| 32 MiB replay | Loading peak | Gameplay peak | Loading GLdc capacity | Gameplay GLdc capacity |
| --- | ---: | ---: | ---: | ---: |
| Valley of the Kings | +1,380 KiB | +1,380 KiB | 408/8/232 KiB | 408/8/232 KiB |
| Karnak | +3,148 KiB | +3,300 KiB | 160/8/152 KiB | 240/8/112 KiB |

### Valley of the Kings stored shotgun texture

The paired 16 MiB trial kept the executable and stored only
`Models/Weapons/DoubleShotgun/Barrels.tex` in `1_00c.gro`. The
196,704-byte payload has the same SHA-256 in both images. The entry
grew by 85,769 bytes and the CDI by 98,109 bytes. The stored trial
omitted verbose logging.

Both runs reached gameplay. The stored trial reached 5.8 seconds and
exhausted the heap on a 24 KiB extension. The deflated control reached
5.7 seconds and requested a 32 KiB extension. Both recorded 392 KiB
loading headroom, 20 KiB gameplay headroom and 32/8/32 KiB GLdc
capacity at both peaks.

### Pack brush shadow mip levels

Each Dreamcast shadow map keeps four mip levels as bytes. The SH4
debug information reports 88 bytes per brush shadow map and 248
bytes per brush polygon, both 12 bytes smaller. The loader and
writer keep the signed 32-bit on-disc field for the first mip level.
A scan of 59,400 campaign shadow maps found stored levels from 6 to 20.

| 16 MiB level | Prior live heap before dictionary preload | With byte mip levels | Saved |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 7,287,312 B | 7,197,128 B | 90,184 B |
| Karnak | 8,138,952 B | 8,051,864 B | 87,088 B |

Valley of the Kings loaded the world and passed the `Barrels.tex`
read. It ran out of heap on another 32 KiB stream allocation before
the next controllable frame, with 16 KiB of headroom. Karnak loaded
the Woman and Elemental Lava models and ran out of heap while loading
entity assets. The error named `Armor_200.mdl`. Its archived model
and texture are both present. The peak left 4 KiB of headroom.
Both peaks had 32/8/32 KiB of GLdc capacity.

### Allocation trace for the remaining stock RAM failures

Both expanded-RAM diagnostic replays with byte mip levels completed
60 seconds. The instrumented ELF adds a 128 KiB allocation ring.
The table gives peaks from that ELF relative to the stock KallistiOS
heap boundary. Both traces recorded zero lost events, unmatched frees
and duplicate live addresses.

| 32 MiB diagnostic replay | Loading peak | Gameplay peak | Loading GLdc capacity | Gameplay GLdc capacity |
| --- | ---: | ---: | ---: | ---: |
| Valley of the Kings | +1,420 KiB | +1,420 KiB | 408/8/232 KiB | 408/8/232 KiB |
| Karnak | +3,192 KiB | +3,364 KiB | 160/8/152 KiB | 264/8/104 KiB |

| Resident allocation site | Valley loading / gameplay | Karnak loading / gameplay |
| --- | ---: | ---: |
| Brush polygon arrays | 1,860,236 / 1,860,236 B | 1,794,992 / 1,794,992 B |
| Shadow layer pages | 778,240 / 778,240 B | 1,265,664 / 1,265,664 B |
| Shared four-byte array allocation site | 1,125,412 / 1,125,412 B | 1,096,632 / 1,100,596 B |
| Fourth-largest site | GLdc blocks, 592,128 / 592,128 B | Brush vertices, 569,320 / 569,320 B |

The largest individual Valley requests at both peaks were a
209,440-byte LTO-shared array, a 208,560-byte BSP node array and a
198,144-byte 16-bit model frame array. Karnak's largest individual
requests were the 104,448-byte GLdc texture name table, a 92,164-byte
ZIP entry array and a 91,760-byte allocation at the shared four-byte
array site.

### Inline short brush triangle vertex lists

Dreamcast polygons with up to four triangle vertices in a small
sector keep their exact sector indices in the existing eight-byte
record. This avoids allocating a separate pointer array. Larger
lists and editable geometry retain pointer arrays. The level format
still stores the original 32-bit indices.

A campaign asset scan found 6,906 eligible lists in Valley of the
Kings and 5,725 in Karnak. The 32-bit host test passed 50,000 read,
copy, move and lookup checks, including sectors outside the inline
range. It also checked editable arrays and invalid input.

| 16 MiB level | Prior live heap before dictionary preload | With inline indices | Saved |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 7,197,128 B | 7,047,104 B | 150,024 B |
| Karnak | 8,051,864 B | 7,916,488 B | 135,376 B |

Valley of the Kings loaded its double shotgun components and reached
10.3 seconds of gameplay. Its next failure was the 18,948-byte growth
allocation in `CRenderer::MakeScreenPolygon`. Loading and gameplay
headroom were 624 KiB and 16 KiB. Karnak reached a 784-byte allocation
at the LTO-shared array site while loading entities, with 4 KiB of
loading headroom. GLdc had 32/8/32 KiB of capacity at each peak.

The two target measurements use the first SH4 build of this change.
The final implementation resolves the sector through the polygon
only when accessing inline indices. The SH4 build and host checks
were repeated for that implementation.

The final build completed the 60-second stock RAM regression in
Hatshepsut and Luxor with deferred precaching. The earlier Luxor
trial with the same precache policy had 216 KiB of gameplay headroom.

| Final 16 MiB replay | Loading headroom | Gameplay headroom | Loading GLdc capacity | Gameplay GLdc capacity |
| --- | ---: | ---: | ---: | ---: |
| Hatshepsut | 3,600 KiB | 3,564 KiB | 208/8/184 KiB | 208/8/192 KiB |
| Luxor | 708 KiB | 412 KiB | 168/8/144 KiB | 240/8/160 KiB |

### Valley of the Kings 16-entry screen-polygon blocks

With 16 entries per allocation instead of 64, the request fell from
18,948 to 4,740 bytes. The 16 MiB trial passed the previous allocation
and stopped on a 6,144-byte request from the shared array site in the
same 10.3-second gameplay window. Loading headroom remained 624 KiB.
Gameplay headroom reached 4 KiB, and GLdc capacity at both peaks was
32/8/32 KiB.

### Spare sound RAM for static shadow masks

The `shadowmaskspu` trial stores eligible immutable shadow masks in a
512 KiB sound RAM arena. It reserves the arena only when the AICA
allocator reports enough contiguous space for it plus 1 MiB for sound.
Small inline masks, large masks and the remainder stay in main RAM.
The unchanged mask bytes are read back into existing scratch storage.

| 16 MiB level | Prior live heap before dictionary preload | Raw masks in sound RAM | Saved in main RAM |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 7,046,920 B | 6,823,096 B | 223,824 B |
| Karnak | 7,916,488 B | 7,611,456 B | 305,032 B |

Valley of the Kings reached 10.6 seconds of gameplay and exhausted
its heap on a 30,720-byte allocation while passing a portal. It had
844 KiB of loading headroom and 28 KiB of gameplay headroom with
32/8/32 KiB of GLdc capacity at both peaks. Karnak reached 75% of
entity loading. A 20 KiB heap extension failed while the loader was
trying to open `Models/Effects/Fire03/Fire.mdl`, whose archive entry
is present. It had 12 KiB of loading headroom and 32/8/80 KiB of list
capacity at the measured peak.

Both raw-mask expanded-RAM replays completed the first minute.
At the sampled gameplay points, Valley of the Kings kept at least
1,059 KiB of sound RAM free and Karnak kept 930 KiB. Both reported
zero stolen or dropped voices. The peak distances below use the
stock KallistiOS heap boundary.

| Raw masks in sound RAM, 32 MiB | Loading peak | Gameplay peak | Loading GLdc capacity | Gameplay GLdc capacity |
| --- | ---: | ---: | ---: | ---: |
| Valley of the Kings | +916 KiB | +916 KiB | 408/8/232 KiB | 408/8/232 KiB |
| Karnak | +2,628 KiB | +2,780 KiB | 160/8/152 KiB | 240/8/112 KiB |

The follow-up stores eligible masks in their existing byte-exact RLE
form when that saves sound RAM. Karnak's pre-dictionary live heap
dropped to 7,342,224 B, saving a further 269,232 B. The host check
exercised raw and packed round trips, alignment, capacity, fallback
and release of the arena.

The packed 16 MiB Karnak replay advanced past the raw trial's failure
and stopped at the 8 KiB window allocation in `CTFileStream::Open_t`.
It reached 4 KiB of heap headroom with 32/8/32 KiB of list capacity,
still during entity loading.

On 32 MiB, the packed trial completed 60 seconds. Loading and gameplay
peaks were 2,368 KiB and 2,544 KiB above the stock boundary. GLdc capacity
was 160/8/152 KiB while loading and 272/8/96 KiB during gameplay. It kept
at least 930 KiB of sound RAM free at the sampled gameplay points and
reported zero stolen or dropped voices.

### Grow the transformed vertex buffer once per sector

Dreamcast stack arrays round a multi-element push to the final
capacity in one growth allocation. The transformed view vertex array
grows in multiples of 64 elements. A host comparison matched 56,240
capacities against the previous incremental rounding rule.

The packed-mask Valley of the Kings trial reduced the portal vertex
request from 30,720 to 27,648 bytes. The heap extension fell by 4 KiB.
The replay still stopped at 10.6 seconds of gameplay. Its loading and
gameplay headroom were 844 KiB and 28 KiB. Both peaks had 32/8/32 KiB
of GLdc capacity.

### Karnak allocation trace with distinct call sites

The 32 MiB diagnostic with packed masks disables identical-code folding
so the four-byte allocation sites are easier to distinguish. It
completed 60 seconds and recorded zero lost events, unmatched frees and
duplicate live addresses. The instrumented loading and gameplay peaks
were 2,532 KiB and 2,692 KiB above the stock KallistiOS boundary.
GLdc capacities at the peaks were 160/8/152 KiB and 264/8/96 KiB.

| Largest live allocation site | Loading peak | Gameplay peak |
| --- | ---: | ---: |
| Brush polygon arrays | 1,794,992 B | 1,794,992 B |
| Shadow layer pages | 1,265,664 B | 1,265,664 B |
| Brush vertex arrays | 569,320 B | 569,320 B |
| 8-bit model animation vertex arrays | 530,048 B | 530,064 B |
| Light entities | 485,100 B | 485,100 B |

A second diagnostic counted asset references held by entity class tables
and compared them with the stock reference counts. After entity loading
and after precaching, Karnak had seven models (12,791 B) and 16 textures
(156,322 B) held solely by those tables. Those payload estimates are much
smaller than the remaining stock RAM gap. The diagnostic replay completed
60 seconds on 32 MiB.

### Reuse brush edge endpoints for clipping

The Dreamcast renderer derives clipping indices from the existing
sector vertex pointers. The SH4 edge record loses its four-byte
working pointer and each edge loses its eight-byte working record.
An asset scan found 15,319 edges in Valley of the Kings and 18,145 in
Karnak. The same serialized endpoints and edge order feed clipping.

| 16 MiB level | Prior live heap before dictionary preload | With shared endpoints | Saved |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 6,822,712 B | 6,628,536 B | 194,176 B |
| Karnak | 7,342,224 B | 7,115,664 B | 226,560 B |

Valley of the Kings cleared the portal vertex allocation and stopped
on an 8,224-byte GLdc block at 10.6 seconds. It had 1,032 KiB of
loading headroom and 4 KiB during gameplay. GLdc capacity was
32/8/32 KiB at the loading peak and 56/8/48 KiB at the gameplay peak.
Karnak finished entity loading and reached 60% of world preparation.
It stopped on a 2,560-byte request in `CEntity::FindCollisionInfo`,
with 4 KiB of heap headroom and 32/8/32 KiB of GLdc capacity.

### Allocate working planes when a sector enters view

World loading retains the precise and collision planes. A sector's
view-space working planes are allocated when the renderer first
clips that sector, and later frames reuse the same allocation.
Mapping lookups before that point compute the same mapping from the
resident collision plane.

In stock RAM Karnak's live heap before dictionary preload fell from
7,115,664 B to 6,858,208 B, a savings of 257,456 B. The replay finished
entity loading and reached 60% of world preparation. A 12,288-byte
collision-grid allocation exhausted the heap. Peak headroom was 4 KiB
and GLdc capacity was 32/8/32 KiB.

### Smaller collision-grid pages and GLdc block trial

The collision grid now allocates 128 records per page instead of
1,024. A cell page is 1,536 bytes, down from 12,288. The host check
passed 40,000 allocations and releases against the expected free-list
order. Karnak cleared the old grid allocation and exhausted the heap
at a 320-byte collision-info allocation during world preparation.
Its loading headroom was 4 KiB and GLdc capacity was 32/8/32 KiB.

A separate GLdc trial reduced nominal growth payloads from 8 KiB to
2 KiB. A host check matched 240 submitted compact streams, including
headers, clipped strips and recycled blocks. In the cumulative Valley
of the Kings build, the world loaded and a 2,080-byte block failed to
allocate before the replay reached its gameplay marker. Peak headroom
was 4 KiB, with GLdc capacity of 194/8/96 KiB. The optional growth
change was reverted after the trial.

The regression build with shared edge endpoints, lazy working planes
and smaller collision-grid pages completed the 60-second stock
replays in Hatshepsut and Luxor with standard GLdc growth. Both used
deferred precaching.

| 16 MiB regression | Loading headroom | Gameplay headroom | Loading GLdc capacity | Gameplay GLdc capacity |
| --- | ---: | ---: | ---: | ---: |
| Hatshepsut | 3,804 KiB | 3,736 KiB | 208/8/184 KiB | 208/8/192 KiB |
| Luxor | 1,116 KiB | 832 KiB | 168/8/144 KiB | 240/8/160 KiB |

### Keep collision movement bounds in the clipping operation

The Dreamcast moving sphere record fell from 64 to 40 bytes. The
model-to-model clipping path builds its movement bounds from the
same projected centers and radius once per moving sphere.

The earlier expanded Karnak trace recorded 437,696 B of live sphere
arrays across the relevant model and brush allocation sites. At the
new record size those arrays would use 164,136 fewer payload bytes.
The stock trial finished entity loading and passed the earlier
collision-info allocation during world preparation. It exhausted
the heap on a 1,024-byte collision-grid request, with 4 KiB of heap
headroom and 32/8/32 KiB of GLdc capacity.

This Release ELF occupies 3,444,716 bytes from its load address
`0x8c010000` through the end of BSS at `0x8c358fec`. Its main sections
include 2,208,456 B of code, 304,428 B of read-only data, 402,836 B of
unwind tables, 80,120 B of initialized data and 388,588 B of BSS.
The stock heap boundary is `0x8cff0000`, 12,892 KiB beyond the loaded
image. That range also holds runtime allocations, including the
64 KiB game thread stack.

The 32 MiB replay completed 60 seconds. Loading and gameplay peaks
were 1,740 KiB and 1,896 KiB above the stock boundary. GLdc capacity
was 160/8/152 KiB while loading and 240/8/112 KiB during gameplay.
The earlier packed-mask build peaked 2,544 KiB above that boundary
in gameplay. The 648 KiB difference covers the cumulative brush,
collision-grid and sphere changes. Sound RAM kept at least 930 KiB
free at the sampled gameplay points, with zero stolen or dropped
voices.

### Keep projected sphere centers in the clipping operation

Dreamcast collision records now hold the unprojected center and radius
in 16 bytes, down from 40 bytes. Clip operations hold their own start
and end centers. Common sphere counts fit inline in the operation.
Larger shapes use a local overflow array that is reused by that operation.
The release build still uses a 64 KiB game stack.

At the world-ready checkpoint in Valley of the Kings, live heap decreased
from 11,209,656 B to 11,152,944 B, saving 56,712 B. The stock runs entered
the session and exhausted the heap just before the gameplay marker.
Karnak passed the previous 1,024-byte grid page allocation and stopped
on a 64-byte collision-info allocation in the same world preparation
stage, with 4 KiB of headroom. The measured 6,839-sphere sample from the
earlier expanded run predicts a 164,136 B payload reduction once all
sampled Karnak entities have been prepared.

### Share empty strings on Dreamcast

Default, cleared and serialized empty strings share a single terminator.
Operations that add characters allocate private writable storage first.
The 80-polygon setting, disc files and replay route were held fixed.

Valley of the Kings freed 164,552 B of live heap at the world-ready
checkpoint, from 11,152,944 B to 10,988,392 B. It reached 10.9 seconds
of gameplay before exhausting the heap. There was 1,604 KiB of loading
headroom and 4 KiB at the gameplay peak. GLdc capacities were 32/8/32
KiB and 408/8/128 KiB at those peaks.

Karnak had 252 KiB more stock heap headroom after entity loading
(676 KiB versus 424 KiB). It completed world preparation and deferred
precaching, reaching the world-ready checkpoint with 196 KiB of stock
headroom and 13,035,160 B of live heap. Session startup exhausted the
heap with 8 KiB remaining while requesting a 20 KiB break increase.
The peak retained GLdc capacities of 32/8/32 KiB.

### Compress model coordinates used only for asset writing

The Dreamcast build stores the editor UVW positions and the original
main-mip positions with lossless LZRW1 compression when it saves space.
Only model writing expands them. The renderer keeps the original UVs,
indices, bump vectors and animation frame data.

| Stock level | Live heap at world ready before | With compressed coordinates | Saved |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 10,988,392 B | 10,878,848 B | 109,544 B |
| Karnak | 13,035,160 B | 12,951,384 B | 83,776 B |

Valley of the Kings reached 10.9 seconds. Loading headroom was 1,712
KiB with 32/8/32 KiB GLdc capacity. Gameplay exhausted the heap with
16 KiB remaining and 408/8/216 KiB of GLdc capacity. Karnak completed
session startup and stopped on an 87,848-byte allocation for the
player model's 79 retained vertices across 278 frames. It had 24 KiB
of headroom and 32/8/32 KiB of GLdc capacity at failure.

### Prepare model rendering buffers per mip

Surface ordering and material flags are still prepared when the model
loads. Per-mip surface and vertex buffers are built on first use and
reused on subsequent frames. Geometry and the 80-polygon policy
are identical to the previous build.

| Stock level | Live heap at world ready before | With lazy render buffers | Saved |
| --- | ---: | ---: | ---: |
| Valley of the Kings | 10,878,848 B | 10,508,600 B | 370,248 B |
| Karnak | 12,951,384 B | 12,625,960 B | 325,424 B |

Valley of the Kings passed the 60-second replay on 16 MiB Flycast.
Loading and gameplay peaks left 364 KiB and 344 KiB, respectively,
with 408/8/232 KiB of GLdc capacity at both peaks.

Karnak started the session with 468 KiB of headroom, passed the player
model and reached 2.0 seconds of gameplay. It stopped while loading
the knife and hand assets. The final heap break was 60 KiB below the
stock limit and the next 64 KiB break increase would cross it. GLdc
capacity was 32/8/32 KiB at the sampled peaks.

### Pack shadow layer flags and mask counts

A 40-byte Dreamcast shadow layer replaces the prior 44-byte record.
The four runtime flags share a word with the mask bit count. Existing
on-disc values keep their full width, with a fallback allocation for
values outside the compact range. Mask contents are unchanged.

Measured at world ready, the stock live heap fell from 10,508,600 B
to 10,430,792 B in Valley of the Kings, saving 77,808 B. The 60-second
replay passed again with 436 KiB of loading headroom and 420 KiB
during gameplay. GLdc capacity at both peaks was 408/8/232 KiB.
Karnak's live heap fell from 12,625,960 B to 12,503,632 B, saving
122,328 B. It passed the earlier load failure and reached 4.9 seconds
of gameplay. A 5,836-byte model mip allocation failed with 4 KiB
remaining. Loading headroom was 180 KiB and GLdc capacity remained
32/8/32 KiB.

### Allocate world relation links in pages

The relation links now reuse the same stable-slot allocator as
shadow layers. A page returns to the heap as soon as its last
relation is removed. List order and per-relation data are unchanged.

Valley of the Kings freed another 27,216 B of live heap at world
ready and passed its replay with 460 KiB of loading headroom and
444 KiB during gameplay. GLdc capacities at both peaks remained
408/8/232 KiB. Karnak freed 91,688 B at world ready, reached 5.0 seconds
of gameplay and stopped on a 32 KiB ZIP read window. It had 280 KiB
of loading headroom, 16 KiB when the request failed, and 32/8/32 KiB
GLdc capacity at both peaks.

### Page compact animation frames and share exact duplicates

Large compact eight-bit animations use pages of up to 8 KiB of vertex
data. Identical post-compaction frames share a page slot. The on-disk
frame order, animation indices and vertex bytes are preserved.

Karnak added 2,192 B at world ready because of the page tables and
frame indices. After both player models loaded, the sampled live
heap was 6 KiB smaller and the heap break was 16 KiB lower. The
standard stock replay still stopped at 5.0 seconds on a 32 KiB ZIP
window. Valley of the Kings passed on stock RAM.

The expanded Karnak control completed 60 seconds. Loading and gameplay
peaks were 564 KiB and 796 KiB above the stock heap ceiling, with
160/8/152 KiB and 256/8/112 KiB of GLdc capacity. These peaks are
1,176 KiB and 1,100 KiB lower than the earlier collision-bounds build.
The comparison covers the cumulative changes since that build. The
lowest sampled sound RAM headroom was 930 KiB, with zero stolen
or dropped voices.

A second stock replay on the same ELF stored eleven original weapon
files without ZIP compression. The archive directory, bytes and CRCs
were verified against the source archive. The CDI grew by 385 sectors.
It stored Hand.tex, the Knife and KnifeItem models and KnifeItem.tex,
and the MiniGun, MiniGunItem, Barrels, Body and Engine models plus
Barrels.tex and Body.tex from the MiniGun directory. This passed the
opening ZIP window and reached 12.5 seconds of gameplay. Loading
headroom was 328 KiB. The next failure needed a 24 KiB break increase
with 8 KiB remaining. GLdc capacity was 32/8/32 KiB at both peaks.

### Store parent placement only on attached entities

Dreamcast entities hold a pointer to a relative placement. The
placement itself is allocated for a child when its parent link is
created or loaded, and freed when the link is removed. The save and
world data still carry the same parent and placement fields.

Karnak's stock world-ready live heap dropped from 12,414,136 B to
12,343,176 B, saving 70,960 B. With the original archive profile the
replay advanced from 5.0 to 6.7 seconds of gameplay. A 2,048-byte
allocation failed with 4 KiB remaining during the weapon load.

### Share identical brush texture-layer sets

A Dreamcast polygon holds one reference to its three loaded texture
layers. Shared records match bit for bit on mapping values and
properties and use the same texture objects. A polygon that changes
its material gets private storage. The host check covered sharing,
bitwise properties, editing, copying and releasing 10,000 sets.

The asset scan found 2,697 unique layer sets in Karnak's 7,229
polygons. Its stock world-ready live heap fell from 12,343,176 B
to 12,198,528 B, a savings of 144,648 B. Loading left 480 KiB of
headroom. The replay again reached 6.7 seconds, where a 2,048-byte
allocation failed with 4 KiB remaining. GLdc capacity was
32/8/32 KiB at both peaks.

### Reduce the texture ZIP read window

With streamed texture frames enabled, the texture read buffer is 8 KiB
for large archive entries. This removes 24 KiB of read-ahead per open
deflated texture and 8 KiB per large stored texture. The existing 4 KiB
NETRICSA override takes precedence. Karnak left 504 KiB of loading
headroom, 24 KiB more than the prior replay. It reached 6.7 seconds and
again exhausted its heap on a 2,048-byte request.

### Store cold model coordinates in sound RAM

The optional coldmodelspu setting lets the compressed editor positions
use up to 192 KiB of sound RAM, with a 1 MiB free-space check before
allocation and allowance for the pending shadow-mask arena. Model
drawing uses the same main-memory data as before. Asset writing reads
back the exact coordinate blocks when needed.

Karnak's world-ready live heap fell from 12,198,744 B to 12,105,064 B,
saving 93,680 B. Loading left 604 KiB of headroom. The stock replay
reached 6.7 seconds and exhausted the heap on an 8,224-byte GLdc
block. GLdc capacities were 32/8/32 KiB at the loading peak and
104/8/32 KiB at the gameplay peak. The lowest sampled free sound
RAM was 933 KiB, with zero reported stolen or dropped voices.

The host position-storage check passed byte-for-byte readback,
padding, release, and fallback when the sound reserve was reached.

### Submit completed opaque batches during the scene

The optional streamopaque setting submits complete opaque batches
to PowerVR before the scene ends and reuses their system-memory blocks.
It flushes between draws and leaves translucent and punch-through
submission order intact. Store queues are released between batches
so texture uploads can continue.

Hatshepsut passed its 60-second 16 MiB regression with 5,084 KiB
of loading headroom and 5,008 KiB during gameplay. GLdc capacities
were 32/8/184 KiB and 32/8/192 KiB. Karnak's original-archive 16 MiB
replay reached 6.8 seconds. At its gameplay peak, GLdc held 32/8/96 KiB
instead of the prior 104/8/32 KiB. It exhausted the heap while growing
the translucent list. Loading headroom was 612 KiB and gameplay
headroom was 4 KiB at the failure. Sound RAM stayed at or above
933 KiB free at the sampled points.

### Share identical entity rotation matrices

Entities loaded with identical rotation matrices share the same
nine floats. A moving entity allocates its own matrix when its
rotation first changes. World and save streams retain the full
matrix fields. The host check covered sharing, movement, resetting
the rotation and releasing 4,680 entities.

With the stored opening weapons and opaque submission enabled,
Karnak's world-ready live heap dropped from 12,104,912 B to
11,979,208 B, saving 125,704 B. The previous 13.1-second replay
stopped on an 8,224-byte polygon block. The new run reached 13.2
seconds, with a higher translucent capacity of 144 KiB and the
same opaque and punch-through capacities of 32 and 8 KiB.
The next 32 KiB break increase failed with 4 KiB of stock headroom.

### Keep precise absolute brush projections local to BSP construction

Dreamcast brush vertices and planes no longer carry pointers to
temporary projection arrays. A sector builds the precise arrays only
when it needs a new BSP tree and passes them explicitly to the builder.
Collisions and serialized geometry use the same coordinates.

Karnak saved 69,608 B of live heap at world ready, from 11,979,208 B
to 11,909,600 B. It ran for 27.4 seconds after the first gameplay
marker and 5.7 seconds after the second marker, which is where the
runner starts the first-minute count. A 12,288-byte allocation during
portal traversal stopped the replay with 12 KiB below the stock
heap boundary. GLdc capacities were 32/8/152 KiB at the loading peak
and 32/8/168 KiB at the gameplay peak.

The same disc passed Valley of the Kings on 16 MiB, with 1,248 KiB
of loading headroom and 1,228 KiB at the gameplay peak. GLdc held
32/8/232 KiB at both peaks.

### Expanded opaque-streaming control

The 32 MiB Karnak build with opaque streaming and the original archive
profile completed 60 seconds. Loading exceeded the stock ceiling by
136 KiB and gameplay exceeded it by 316 KiB, with GLdc capacities of
32/8/152 KiB and 32/8/168 KiB. Compared with the expanded paged-frame
control, the cumulative changes lowered the peaks by 428 KiB and
480 KiB, respectively. Sound RAM stayed at or above 824 KiB free
at the sampled points, with no reported stolen or dropped voices.

### Keep shadow cache pointers in allocated draw state

Each Dreamcast shadow map stores its cached and dynamic pixel pointers
and cached byte count in its optional draw state. Unused maps carry
none of those fields. Maps that start caching receive the same buffers,
and uncache releases them before releasing the draw state.

Karnak's stock world-ready live heap fell from 11,909,600 B to
11,822,440 B, saving 87,160 B. The replay passed the portal
allocation and ran for 20.6 seconds after the second gameplay marker.
The next failure requested a 20 KiB break increase with 12 KiB
below the stock heap ceiling. Loading headroom was 124 KiB.
GLdc capacities were 32/8/152 KiB at the loading peak and
32/8/168 KiB during gameplay. Sampled sound RAM stayed at or above
860 KiB free with zero reported stolen or dropped voices.

### Allocate model color names only when present

All 359 archived campaign models examined had zero named colors.
The Dreamcast build allocates the name table only for a model with
a named color. Reading, writing and setting color names still use
the original slot indices.

The stock Karnak test combined this change with a 48 KiB game thread
stack in place of the 64 KiB stack used for the baseline. World-ready
live heap fell from 11,822,440 B to 11,792,544 B, saving 29,896 B.
The stack configuration accounts for 16,384 B and the remaining
13,512 B is the measured difference at that checkpoint.

The replay ran 38.7 seconds after the second gameplay marker.
Loading left 156 KiB below the stock heap limit. At the gameplay
peak, GLdc held 32/8/168 KiB. The heap exhausted with 4 KiB
remaining when CClientInterface::Send attempted to allocate a
1,456-byte packet. The minimum sampled available sound RAM was
824 KiB, with zero reported stolen or dropped voices.

### Page transformed portal vertices

Transformed view vertices now grow in 64-vertex pages. Each payload
allocation is 1,536 bytes, and a new sector keeps the pages already
used by the clipper. Both paths preserve the original logical order.
A host check wrote and read 8,257 vertices across page boundaries and
verified that the same pages were reused on the next frame.

The stock Karnak replay with the 64 KiB game stack ran for 28.3 seconds
of gameplay and stopped on a 10,244-byte delayed-event allocation.
The same executable with six Scorpman sounds and the weapon flare
model and texture stored without compression ran for 29.2 seconds.
World-ready live heap fell by 296 B in the matched archive test. Both
runs had 136 KiB of loading headroom, and gameplay stopped at 4 KiB.
GLdc capacities were 32/8/152 KiB at the loading peak and 32/8/168 KiB
during gameplay.

### Size packet storage for each payload

A Dreamcast packet now reserves 96 inline bytes for its header and
payload. The SH-4 allocation in `CClientInterface::Send` fell from
1,456 B to 148 B, saving 1,308 B for packets that fit inline. Larger
packets allocate their actual length separately. A host test compared
serialized bytes and checked copy, assignment, reset and readback for
payloads from 1 to 1,400 bytes, including both sides of the inline limit.

With the same 64 KiB game stack and stored assets as the preceding
29.2-second trial, Karnak reached 50.1 seconds on 16 MiB. Loading headroom
was 144 KiB. Gameplay reached 4 KiB of headroom and the next 4 KiB
break advance was refused. GLdc capacities at both peaks were unchanged.

### Reduce the opaque reservation when streaming

With `smallgllists` and `streamopaque`, segmented GLdc starts the
opaque list at its 512-record streaming threshold. The initial opaque
block is 16 KiB, down from 32 KiB. Subsequent draws can still grow or
borrow blocks. World-ready live heap fell 16,200 B in the matched
48 KiB stack runs. The gameplay peak moved from 32/8/168 KiB to
32/8/152 KiB of opaque, punch-through and translucent capacity.

### Share one delayed event per range broadcast

The Dreamcast queue keeps one copy of a range broadcast's event until
its last recipient is released. Recipients keep their original order and
still receive the same const event data. A broadcast to N recipients now
makes one virtual event allocation instead of N. Sending directly to one
entity keeps its existing ownership path.

### Grow the ZIP handle table in stable blocks

The Dreamcast handle table grows in eight-handle blocks. Open zlib
streams stay at the same address when another block is allocated.
Karnak's world-ready live heap fell 26,176 B, from 11,776,952 B to
11,750,776 B, with the same disc and 48 KiB game thread stack.

| Stock 16 MiB Karnak replay | Gameplay reached | Loading headroom | Gameplay headroom | Loading GLdc | Gameplay GLdc |
| --- | ---: | ---: | ---: | ---: | ---: |
| Small packets, 48 KiB stack | 58.0 s | 160 KiB | 4 KiB | 32/8/152 KiB | 32/8/168 KiB |
| Smaller opaque reservation | 49.2 s | 176 KiB | 4 KiB | 16/8/152 KiB | 32/8/152 KiB |
| Shared range broadcast payloads | 46.3 s | 176 KiB | 4 KiB | 16/8/152 KiB | 32/8/152 KiB |
| Eight-handle ZIP blocks | **60 s completed** | 204 KiB | 20 KiB | 16/8/152 KiB | 32/8/152 KiB |

The passing run drew 401 frames after NETRICSA closed, with at least
824 KiB of sampled free sound RAM and no reported stolen or dropped voices.
These are stock-ceiling readings. An expanded-memory run was skipped.

### Pack ZIP directory flags with entry sizes

The Dreamcast directory keeps each ZIP flag in the unused high bit of
a size word. The reader still accepts the full non-negative signed
32-bit size range, and the offset and CRC keep their original widths.
This removes eight payload bytes per entry. World-ready live heap in
Karnak fell another 20,272 B, from 11,750,776 B to 11,730,504 B.

The stock replay completed the same 60 seconds and 401 gameplay frames.
Loading headroom increased from 204 to 224 KiB, and gameplay headroom
increased from 20 to 44 KiB. The GLdc capacities at both peaks stayed
at 16/8/152 KiB and 32/8/152 KiB, respectively. At sampled points,
sound RAM had at least 824 KiB free and no voices were stolen or dropped.

### Extended Karnak replay and stock regressions

The compact-directory build completed a 180-second stock Karnak replay.
Gameplay started at VBlank 36,477 and ended at 47,277, after 751 more
rendered frames. The extended route kept sending movement, turns and
fire input through 131 seconds. Loading and gameplay heap headroom
were 224 and 44 KiB, with the same GLdc capacities as the first-minute
test. The sampled stack high-water mark was 24,808 B of 49,152 B.
Sound RAM kept at least 824 KiB free with zero reported stolen or
dropped voices.

The preceding eight-handle build also passed the 60-second Hatshepsut
and Valley of the Kings regressions on the same disc profile:

| Map | Loading headroom | Gameplay headroom | Loading GLdc | Gameplay GLdc |
| --- | ---: | ---: | ---: | ---: |
| Hatshepsut | 5,256 KiB | 5,188 KiB | 16/8/184 KiB | 32/8/176 KiB |
| Valley of the Kings | 1,412 KiB | 1,388 KiB | 16/8/232 KiB | 32/8/216 KiB |

Both archives were rebuilt using the README commands and matched the
replay archives byte for byte. The three tested world files for
Hatshepsut, Valley of the Kings and Karnak matched the base game files.

### Final stock campaign regression

All 15 maps loaded and completed a 3,600-VBlank controller replay
after their gameplay marker. Hatshepsut and Valley of the Kings used
the eight-handle build above. The other 13 used the compact-directory
build. All used the same campaign disc options and archive recipe,
the 80-polygon threshold, a 48 KiB game thread stack and a 16 MiB
Flycast configuration. Expanded-memory repeats were skipped.

| Campaign map | Loading headroom | Gameplay headroom | Loading GLdc | Gameplay GLdc |
| --- | ---: | ---: | ---: | ---: |
| Hatshepsut | 5,256 KiB | 5,188 KiB | 16/8/184 KiB | 32/8/176 KiB |
| Sand Canyon | 4,692 KiB | 4,640 KiB | 16/8/200 KiB | 32/8/184 KiB |
| Tomb of Ramses | 4,260 KiB | 4,000 KiB | 16/8/184 KiB | 16/8/264 KiB |
| Valley of the Kings | 1,412 KiB | 1,388 KiB | 16/8/232 KiB | 32/8/216 KiB |
| Moon Mountains | 6,776 KiB | 6,688 KiB | 16/8/200 KiB | 32/8/184 KiB |
| Oasis | 5,980 KiB | 5,580 KiB | 16/40/208 KiB | 32/40/200 KiB |
| Dunes | 7,304 KiB | 7,200 KiB | 16/8/208 KiB | 32/8/216 KiB |
| Suburbs | 7,612 KiB | 7,580 KiB | 16/32/192 KiB | 32/32/176 KiB |
| Sewers | 8,068 KiB | 8,068 KiB | 32/8/104 KiB | 32/8/104 KiB |
| Metropolis | 5,492 KiB | 5,444 KiB | 16/72/184 KiB | 32/72/168 KiB |
| Alley of the Sphinxes | 5,940 KiB | 5,700 KiB | 16/40/288 KiB | 32/48/264 KiB |
| Karnak | 224 KiB | 44 KiB | 16/8/152 KiB | 32/8/152 KiB |
| Luxor | 2,956 KiB | 2,696 KiB | 16/8/176 KiB | 32/8/168 KiB |
| Sacred Yards | 4,608 KiB | 4,176 KiB | 16/16/208 KiB | 32/16/192 KiB |
| The Great Pyramid | 4,120 KiB | 4,040 KiB | 16/8/216 KiB | 32/8/224 KiB |

The maximum sampled game stack use in the 12-map compact-directory
batch was 24,916 B of 49,152 B, observed in Dunes and Suburbs.
