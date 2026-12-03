# Campaign stock-RAM Flycast replays

Direct level starts from a fresh boot, on Normal difficulty with standard
entity precache, packed GLdc, fast GD-ROM, original archive compression
and the `b7a3192` executable. The profile adds `lowrammodelmips=120` to
`uploadonlyshadows`, `compactrainmaps` and `compactnetricsa`. The cap
can select coarser existing world-model mips.

Values are the sampled loading and first-minute gameplay heap peaks,
relative to the stock KallistiOS ceiling `0x8cff0000`. Gameplay begins
after the opening cameras and NETRICSA clear. Each completed gameplay
window includes confirmed simulation progress. A dash in a peak field
indicates that the replay stopped before that phase.

The corrected deferred-precache replays restart the gameplay timer if
NETRICSA opens after rendering has begun. This keeps delayed opening
dialogs out of the completed gameplay window.

These are isolated emulator replays. Full-level completion, transitions
between maps, and physical hardware remain to be validated.

The smaller-footprint profile also sets `smallgllists`, `lazyeffectframes`,
`streamaica`, `streamtexframes` and `shareglblocks`. A deferred-precache
replay sets `gam_iPrecachePolicy=0` before starting the session. The stored
NETRICSA tests use ZIP-stored computer images with identical extracted
content. The 80- and 60-polygon trials change the cap in the smaller-footprint
profile and can select coarser existing mips. The trial with stored WAVs
also defers precache and stores `Models/Enemies/Eyeman/Sounds/Idle.wav`
and `Sounds/Misc/RollingStone.wav` with identical extracted bytes.

The WAV-window replays use the same executable settings with a source
change that selects a 4 KiB archive read window for WAVs when `streamaica`
is active. Sand Canyon keeps the same two stored WAVs and deferred
precache as its control. Hatshepsut uses original archive compression
and standard entity precache.

The combined model-reference and WAV-window runs use the original sound
archives. Entity precache is standard unless the trial specifies deferral.
The 80- and 60-polygon combined profiles
store the NETRICSA textures and use the existing mip choices for their
respective caps.

The stored-message trial also stores the 842-byte entry
`Data/Messages/Background/AlleyOfSphinxesStart.txt`. The unpacked
message is unchanged and its archive payload grows by 361 B.

The bounded ZIP history trial keeps the earlier disc content. The bundled
raw inflater reserves its entire history buffer at open. The trial uses
the power of two that covers the uncompressed
entry, from 512 B up to 32 KiB. A host run using the bundled inflater
verified 858 small archive entries byte-for-byte. It measured 31,744 B
less initialization allocation for the 842-byte message. The replay
peaks varied by profile, including a 24 KiB gameplay increase on
Hatshepsut and a 20 KiB reduction on the deferred Alley replay.

The version 3 conversion trial reserves the expanded pixel buffer once
and converts packed pixels from the end of that buffer. For the Alley
allocation shown below, this avoids 98,298 B of simultaneous staging.
The host compared the original and in-place conversions for all source
pixel values in both 16-bit formats and in multiframe layouts.

The projectile-media trial uses the published executable and converts
`Models/Enemies/Headman/Projectile/Texture.tex` to version 4 in a
staged archive. The nine RGB frames use the original unpacking formula
and the animation metadata is byte-identical. The repacker verified
2,266 unchanged archive entries.

The disc startup profile reads `gam_iPrecachePolicy=0` from
`Scripts/Game_startup.ini`. The replay harness selects the level and
sends controller input.

The packed shadow rectangle trial keeps the same archives, startup
script, GLdc settings and 64 KiB game stack. Only the executable
changes. The four coordinates retain their signed 32-bit file format.

The packed and control Metropolis movement routes finished with different
draw counts. The after-setup live heap and loading peaks are directly
comparable. The gameplay peaks include the different rendered views.

An initial-window failure means the route timer started and the replay
recorded no subsequent simulation speed sample of at least 50%.

Shared brush mappings use byte-for-byte equality. The 60-polygon trial
keeps the packed shadow trial disc data and settings. The Sand Canyon
trial keeps its established 80-polygon profile and standard precache.

The GLdc block and scratch trials use the smaller immediate-mode
profile with the same archives and deferred precache. The first-level
scratch regression uses standard precache, the 120-polygon limit and
the original archive compression. The stored UI trials keep the
decoded opening message and crosshair bytes identical.

## 120-polygon profile

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | World loaded, failure before gameplay, -24 KiB / — | 60 s completed, +260 KiB / +300 KiB |
| 2. Sand Canyon | World loaded, failure before gameplay, -32 KiB / — | 60 s completed, +448 KiB / +684 KiB |
| 3. Tomb of Ramses | Loading failed, -16 KiB / — | 60 s completed, +2,888 KiB / +3,548 KiB |
| 4. Valley of the Kings | Loading failed, -4 KiB / — | 60 s completed, +7,236 KiB / +7,468 KiB |
| 5. Moon Mountains | 60 s completed, -844 KiB / -804 KiB | 60 s completed, -844 KiB / -804 KiB |
| 6. Oasis | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +252 KiB / +300 KiB |
| 7. Dunes | 60 s completed, -1,976 KiB / -1,812 KiB | 60 s completed, -1,976 KiB / -1,812 KiB |
| 8. Suburbs | 60 s completed, -2,176 KiB / -2,156 KiB | 60 s completed, -2,176 KiB / -2,156 KiB |
| 9. Sewers | 60 s completed, -2,616 KiB / -2,616 KiB | 60 s completed, -2,616 KiB / -2,616 KiB |
| 10. Metropolis | Loading failed, -176 KiB / — | 60 s completed, +2,000 KiB / +2,028 KiB |
| 11. Alley of the Sphinxes | Loading failed, -64 KiB / — | 60 s completed, +1,152 KiB / +1,312 KiB |
| 12. Karnak | Loading failed, -12 KiB / — | 60 s completed, +11,504 KiB / +11,820 KiB |
| 13. Luxor | Loading failed, -4 KiB / — | 60 s completed, +6,824 KiB / +7,324 KiB |
| 14. Sacred Yards | Loading failed, -4 KiB / — | 60 s completed, +3,812 KiB / +3,812 KiB |
| 15. The Great Pyramid | Loading failed, -44 KiB / — | 60 s completed, +3,424 KiB / +3,560 KiB |

## 120-polygon profile with a smaller loading footprint

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -208 KiB / -172 KiB | 60 s completed, -208 KiB / -172 KiB |
| 2. Sand Canyon | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +340 KiB / +392 KiB |
| 4. Valley of the Kings | Loading failed, -24 KiB / — | 60 s completed, +6,836 KiB / +6,868 KiB |
| 6. Oasis | World loaded, failure before gameplay, -52 KiB / — | 60 s completed, +132 KiB / +216 KiB |
| 10. Metropolis | Loading failed, -4 KiB / — | 60 s completed, +1,920 KiB / +1,920 KiB |
| 11. Alley of the Sphinxes | World loaded, failure before gameplay, -16 KiB / — | 60 s completed, +956 KiB / +960 KiB |

## 120-polygon profile with entity precache deferred

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | Failed 1.6 s into initial window, -560 KiB / -8 KiB | 60 s completed, +332 KiB / +664 KiB |

## Smaller 120-polygon profile with entity precache deferred

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | World loaded, failure before gameplay, -24 KiB / — | 60 s completed, +248 KiB / +312 KiB |

## 120-polygon profile with stored NETRICSA textures

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 6. Oasis | World loaded, failure before gameplay, -8 KiB / — | 60 s completed, +252 KiB / +300 KiB |

## Smaller loading profile with an 80-polygon cap

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | World loaded, failure before gameplay, -12 KiB / — | 60 s completed, +44 KiB / +116 KiB |

## Smaller 80-polygon profile with stored NETRICSA textures

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | World loaded, failure before gameplay, -8 KiB / — | 60 s completed, +0 KiB / +64 KiB |
| 6. Oasis | 60 s completed, -236 KiB / -136 KiB | 60 s completed, -236 KiB / -136 KiB |

## Smaller 80-polygon profile with stored textures and deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | Failed 12.1 s into gameplay, -92 KiB / -24 KiB | 60 s completed, -92 KiB / +20 KiB |

## Smaller 80-polygon profile with stored textures and two stored WAVs

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | Failed 15.1 s into gameplay, -48 KiB / -4 KiB | 60 s completed, -48 KiB / +12 KiB |

## Smaller 60-polygon profile with stored NETRICSA textures

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | 60 s completed, -80 KiB / -20 KiB | 60 s completed, -80 KiB / +12 KiB |

## Smaller 120-polygon profile with 4 KiB WAV read windows

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -208 KiB / -208 KiB | 60 s completed, -208 KiB / -208 KiB |
| 2. Sand Canyon | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +340 KiB / +416 KiB |

## Smaller 80-polygon profile with stored textures, two stored WAVs and 4 KiB WAV read windows

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | 60 s completed, -92 KiB / -12 KiB | 60 s completed, -92 KiB / -12 KiB |

## Smaller 120-polygon profile with compact model references and WAV read windows

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -404 KiB / -404 KiB | 60 s completed, -404 KiB / -404 KiB |
| 2. Sand Canyon | World loaded, failure before gameplay, -12 KiB / — | 60 s completed, +160 KiB / +180 KiB |
| 5. Moon Mountains | 60 s completed, -1,536 KiB / -1,536 KiB | 60 s completed, -1,536 KiB / -1,536 KiB |
| 7. Dunes | 60 s completed, -2,308 KiB / -2,180 KiB | 60 s completed, -2,308 KiB / -2,180 KiB |
| 8. Suburbs | 60 s completed, -2,532 KiB / -2,512 KiB | 60 s completed, -2,532 KiB / -2,512 KiB |
| 9. Sewers | 60 s completed, -3,000 KiB / -3,000 KiB | 60 s completed, -3,000 KiB / -3,000 KiB |

## Smaller 80-polygon profile with stored textures, compact model references and WAV read windows

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | 60 s completed, -156 KiB / -68 KiB | 60 s completed, -156 KiB / -68 KiB |
| 6. Oasis | 60 s completed, -496 KiB / -396 KiB | 60 s completed, -496 KiB / -396 KiB |
| 11. Alley of the Sphinxes | Failed 0.2 s into initial window, -532 KiB / -16 KiB | 60 s completed, +184 KiB / +224 KiB |

## Smaller 60-polygon profile with stored textures, compact model references and WAV read windows

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | Failed 0.3 s into initial window, -668 KiB / -12 KiB | 60 s completed, +40 KiB / +80 KiB |

## Combined 80-polygon profile with stored textures and deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 3. Tomb of Ramses | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +1,540 KiB / +2,016 KiB |
| 10. Metropolis | Failed 35.6 s into initial window, -1,552 KiB / -4 KiB | 60 s completed, +792 KiB / +1,152 KiB |
| 11. Alley of the Sphinxes | Failed 10.2 s into initial window, -168 KiB / -4 KiB | 60 s completed, -168 KiB / +284 KiB |

## Combined 60-polygon profile with stored textures and deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | Failed 10.4 s into initial window, -296 KiB / -44 KiB | 60 s completed, -296 KiB / +148 KiB |

## Combined 60-polygon profile with a stored NETRICSA opening message

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | Failed 0.4 s into initial window, -668 KiB / -4 KiB | 60 s completed, +36 KiB / +80 KiB |

## Combined 120-polygon profile with bounded ZIP history

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -404 KiB / -380 KiB | 60 s completed, -404 KiB / -380 KiB |

## Combined 60-polygon profile with bounded ZIP history

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +36 KiB / +100 KiB |

## Combined 60-polygon profile with bounded ZIP history and deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | Failed 10.4 s into initial window, -296 KiB / -64 KiB | 60 s completed, -296 KiB / +128 KiB |

## Combined 120-polygon profile with in-place version 3 texture conversion

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -412 KiB / -388 KiB | 60 s completed, -412 KiB / -388 KiB |

## Combined 60-polygon profile with in-place version 3 texture conversion

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +40 KiB / +104 KiB |

## Combined 60-polygon profile with in-place version 3 conversion and deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | Failed 10.2 s into initial window, -296 KiB / -140 KiB | 60 s completed, -296 KiB / +52 KiB |

## Combined 60-polygon profile with in-place texture conversion, bounded ZIP history and deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | Failed 10.2 s into initial window, -296 KiB / -160 KiB | 60 s completed, -296 KiB / +32 KiB |

## Combined 60-polygon profile with the streamable Headman projectile animation

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | Failed 0.3 s into initial window, -668 KiB / -4 KiB | 60 s completed, +40 KiB / +84 KiB |

## Combined 60-polygon profile with the streamable Headman projectile and deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 11. Alley of the Sphinxes | 60 s completed, -296 KiB / -136 KiB | 60 s completed, -296 KiB / -136 KiB |

## Streamable Headman projectile and deferred precache from the disc startup script

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -1,636 KiB / -1,588 KiB | 60 s completed, -1,636 KiB / -1,588 KiB |
| 3. Tomb of Ramses | World loaded, failure before gameplay, -8 KiB / — | 60 s completed, +1,476 KiB / +1,844 KiB |
| 10. Metropolis | Failed 35.6 s into initial window, -1,644 KiB / -24 KiB | 60 s completed, +728 KiB / +1,064 KiB |
| 11. Alley of the Sphinxes | 60 s completed, -296 KiB / -136 KiB | 60 s completed, -296 KiB / -136 KiB |

## Packed shadow layer rectangles with the same 60-polygon disc profile

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -1,768 KiB / -1,720 KiB | 60 s completed, -1,768 KiB / -1,720 KiB |
| 3. Tomb of Ramses | World loaded, failure before gameplay, -40 KiB / — | 60 s completed, +1,064 KiB / +1,508 KiB |
| 10. Metropolis | Failed 35.8 s into initial window, -1,736 KiB / -4 KiB | 60 s completed, +632 KiB / +708 KiB |

## Shared brush texture mappings and packed shadow rectangles with deferred precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -1,900 KiB / -1,856 KiB | 60 s completed, -1,900 KiB / -1,856 KiB |
| 3. Tomb of Ramses | World loaded, failure before gameplay, -124 KiB / — | 60 s completed, +824 KiB / +1,232 KiB |
| 10. Metropolis | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +456 KiB / +532 KiB |
| 11. Alley of the Sphinxes | 60 s completed, -400 KiB / -244 KiB | 60 s completed, -400 KiB / -244 KiB |

## Shared brush texture mappings and packed shadow rectangles with standard precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | 60 s completed, -256 KiB / -172 KiB | 60 s completed, -256 KiB / -172 KiB |

## Shared brush triangle indices with the same 60-polygon disc profile

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -1,996 KiB / -1,948 KiB | 60 s completed, -1,996 KiB / -1,948 KiB |
| 3. Tomb of Ramses | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +700 KiB / +1,108 KiB |
| 10. Metropolis | Failed 35.8 s into initial window, -2,012 KiB / -4 KiB | 60 s completed, +356 KiB / +432 KiB |
| 11. Alley of the Sphinxes | 60 s completed, -448 KiB / -288 KiB | 60 s completed, -448 KiB / -288 KiB |

## Shared brush triangle indices with the 80-polygon Sand Canyon profile

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 2. Sand Canyon | 60 s completed, -344 KiB / -280 KiB | 60 s completed, -344 KiB / -280 KiB |

## Shared triangle indices with the smaller immediate-mode GLdc reservation

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 3. Tomb of Ramses | Failed 0.9 s into initial window, -80 KiB / -4 KiB | 60 s completed, +524 KiB / +932 KiB |
| 10. Metropolis | Failed 35.8 s into initial window, -2,188 KiB / -36 KiB | 60 s completed, +180 KiB / +256 KiB |
| 11. Alley of the Sphinxes | 60 s completed, -624 KiB / -464 KiB | 60 s completed, -624 KiB / -464 KiB |

## Compact GLdc draws packed across list blocks

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 3. Tomb of Ramses | Failed 0.9 s into initial window, -80 KiB / -4 KiB | 60 s completed, +504 KiB / +820 KiB |
| 10. Metropolis | Failed 35.8 s into initial window, -2,188 KiB / -4 KiB | 60 s completed, +128 KiB / +212 KiB |
| 11. Alley of the Sphinxes | 60 s completed, -660 KiB / -500 KiB | 60 s completed, -660 KiB / -500 KiB |

## Compact GLdc list packing with bounded indexed triangle scratch

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 3. Tomb of Ramses | Failed 0.9 s into initial window, -76 KiB / -4 KiB | 60 s completed, +456 KiB / +784 KiB |
| 10. Metropolis | Failed 35.9 s into initial window, -2,184 KiB / -4 KiB | 60 s completed, +36 KiB / +108 KiB |

## Bounded indexed triangle scratch with standard first-level precache

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 1. Hatshepsut | 60 s completed, -872 KiB / -840 KiB | 60 s completed, -872 KiB / -840 KiB |

## Compact GLdc list packing with a stored Crosshair1 texture

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 10. Metropolis | Failed 35.9 s into initial window, -2,188 KiB / -4 KiB | 60 s completed, +132 KiB / +212 KiB |

## Bounded triangle scratch with the stored opening message and crosshair

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 10. Metropolis | World loaded, failure before gameplay, -8 KiB / — | 60 s completed, +32 KiB / +116 KiB |

## Bounded triangle scratch and stored UI entries with a 40-polygon cap

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 10. Metropolis | Failed 9.0 s into initial window, -36 KiB / -4 KiB | 60 s completed, -36 KiB / +52 KiB |

## 40-polygon profile with the projectile texture also stored

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 10. Metropolis | Failed 12.2 s into initial window, -36 KiB / -8 KiB | 60 s completed, -36 KiB / +16 KiB |

## 30-polygon profile with the same stored assets

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 3. Tomb of Ramses | World loaded, failure before gameplay, -4 KiB / — | 60 s completed, +384 KiB / +672 KiB |
| 10. Metropolis | 60 s completed, -48 KiB / -16 KiB | 60 s completed, -48 KiB / -16 KiB |

## 40-polygon profile with a 40 KiB game thread stack

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 10. Metropolis | Failed 12.2 s into initial window, -60 KiB / -4 KiB | 60 s completed, -60 KiB / +0 KiB |

## 30-polygon profile with a 40 KiB game thread stack

| Level | 16 MiB outcome, loading / gameplay peak | 32 MiB outcome, loading / gameplay peak |
| --- | --- | --- |
| 10. Metropolis | 60 s completed, -96 KiB / -40 KiB | 60 s completed, -96 KiB / -40 KiB |

## Replay details

### 1. Hatshepsut (`mips120`)

**16 MiB.** Replay `campaign-01-mips120-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfea000` (-24 KiB) at vblank 30672. GLdc opaque/punch-through/translucent capacity 164/48/104 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cecb000, live 11697440 B, free 141072 B, models 121 used / 121 total, model data 2599256 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1236 KB left of 16 MB; video RAM for textures: 4555 KB used, 403 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfea000, diff 32768`

**32 MiB.** Replay `campaign-01-mips120-32`. 60 s completed.

- Loading peak `0x8d031000` (+260 KiB) at vblank 30782. GLdc opaque/punch-through/translucent capacity 240/48/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d03b000` (+300 KiB) at vblank 33449. GLdc opaque/punch-through/translucent capacity 308/48/278 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 73, 99, 100, 100, 98, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cecb000, live 11697440 B, free 141072 B, models 121 used / 121 total, model data 2599256 B`

### 2. Sand Canyon (`mips120`)

**16 MiB.** Replay `sand-mips120-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfe8000` (-32 KiB) at vblank 25889. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 64 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cf60000, live 12244936 B, free 203880 B, models 110 used / 110 total, model data 2166510 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 640 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff7000, was 0x8cfe8000, diff 61440`
- `SSDC: OUT OF MEMORY: new of 58 KB (59396 bytes) by 8c08115a`
  Allocation caller `CRenderer::RenderOneModel(CEntity&, CModelObject&, CPlacement3D const&, float, long, unsigned long)` (Engine/Rendering/RenderModels.cpp:395).

**32 MiB.** Replay `sand-mips120-32`. 60 s completed.

- Loading peak `0x8d060000` (+448 KiB) at vblank 26037. GLdc opaque/punch-through/translucent capacity 350/48/176 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d09b000` (+684 KiB) at vblank 27789. GLdc opaque/punch-through/translucent capacity 576/48/212 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 86, 100, 96, 100, 98, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cf60000, live 12244936 B, free 203880 B, models 110 used / 110 total, model data 2166510 B`

### 3. Tomb of Ramses (`mips120`)

**16 MiB.** Replay `campaign-03-mips120-16`. Loading failed.

- Loading peak `0x8cfec000` (-16 KiB) at vblank 20394. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'loading entities' 75%  (RAM: 188 KB left of 16 MB; video RAM for textures: 3098 KB used, 1860 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfec000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Allocation caller `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).

**32 MiB.** Replay `campaign-03-mips120-32`. 60 s completed.

- Loading peak `0x8d2c2000` (+2,888 KiB) at vblank 26083. GLdc opaque/punch-through/translucent capacity 130/48/152 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d367000` (+3,548 KiB) at vblank 27532. GLdc opaque/punch-through/translucent capacity 316/48/432 KiB. Draw scratch 112 KiB.
- Logged simulation speed samples during gameplay 71, 101, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8d23f000, live 15184912 B, free 274464 B, models 116 used / 116 total, model data 2641448 B`

### 4. Valley of the Kings (`mips120`)

**16 MiB.** Replay `campaign-04-mips120-16`. Loading failed.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 25406. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'loading models' 75%  (RAM: 188 KB left of 16 MB; video RAM for textures: 3205 KB used, 1753 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 2 KB (2132 bytes) by 8c04d5fa`
  Allocation caller `CStaticArray<MappingSurface>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**32 MiB.** Replay `campaign-04-mips120-32`. 60 s completed.

- Loading peak `0x8d701000` (+7,236 KiB) at vblank 35841. GLdc opaque/punch-through/translucent capacity 502/48/216 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8d73b000` (+7,468 KiB) at vblank 36799. GLdc opaque/punch-through/translucent capacity 750/48/252 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 42, 101, 100, 101, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8d5ab000, live 18834128 B, free 213344 B, models 144 used / 144 total, model data 3530956 B`

### 5. Moon Mountains (`mips120`)

**16 MiB.** Replay `moon-mips120-16`. 60 s completed.

- Loading peak `0x8cf1d000` (-844 KiB) at vblank 28941. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf27000` (-804 KiB) at vblank 29435. GLdc opaque/punch-through/translucent capacity 304/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 81, 100, 100, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce20000, live 11030576 B, free 107520 B, models 123 used / 123 total, model data 2908161 B`

**32 MiB.** Replay `moon-mips120-32`. 60 s completed.

- Loading peak `0x8cf1d000` (-844 KiB) at vblank 28941. GLdc opaque/punch-through/translucent capacity 244/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf27000` (-804 KiB) at vblank 29435. GLdc opaque/punch-through/translucent capacity 304/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 81, 100, 100, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce20000, live 11030576 B, free 107520 B, models 123 used / 123 total, model data 2908161 B`

### 6. Oasis (`mips120`)

**16 MiB.** Replay `campaign-06-mips120-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 30458. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cfa3000, live 12482040 B, free 241208 B, models 141 used / 141 total, model data 3462696 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 372 KB left of 16 MB; video RAM for textures: 4354 KB used, 604 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfef000, diff 16384`
- `Cannot load 'Textures/Computer/Messages/Oasis/OasisStart.tex':` `(/cd/1_00c.gro/Textures/Computer/Messages/Oasis/OasisStart.tex) Cannot init inflation - ZLIB error: Z_MEM_ERROR     - (null)`

**32 MiB.** Replay `campaign-06-mips120-32-r2`. 60 s completed.

- Loading peak `0x8d02f000` (+252 KiB) at vblank 31119. GLdc opaque/punch-through/translucent capacity 264/48/216 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d03b000` (+300 KiB) at vblank 32055. GLdc opaque/punch-through/translucent capacity 264/48/228 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 101, 100, 100, 99, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cfa3000, live 12482040 B, free 241208 B, models 141 used / 141 total, model data 3462696 B`

### 7. Dunes (`mips120`)

**16 MiB.** Replay `campaign-07-mips120-16`. 60 s completed.

- Loading peak `0x8ce02000` (-1,976 KiB) at vblank 28896. GLdc opaque/punch-through/translucent capacity 220/48/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8ce2b000` (-1,812 KiB) at vblank 29361. GLdc opaque/punch-through/translucent capacity 280/48/304 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 13, 100, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ccf2000, live 9725120 B, free 175984 B, models 134 used / 134 total, model data 3125042 B`

**32 MiB.** Replay `campaign-07-mips120-32`. 60 s completed.

- Loading peak `0x8ce02000` (-1,976 KiB) at vblank 28896. GLdc opaque/punch-through/translucent capacity 220/48/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8ce2b000` (-1,812 KiB) at vblank 29361. GLdc opaque/punch-through/translucent capacity 280/48/304 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 13, 100, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ccf2000, live 9725120 B, free 175984 B, models 134 used / 134 total, model data 3125042 B`

### 8. Suburbs (`mips120`)

**16 MiB.** Replay `campaign-08-mips120-16`. 60 s completed.

- Loading peak `0x8cdd0000` (-2,176 KiB) at vblank 30951. GLdc opaque/punch-through/translucent capacity 204/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cdd5000` (-2,156 KiB) at vblank 31424. GLdc opaque/punch-through/translucent capacity 264/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 37, 101, 100, 100, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ccbb000, live 9499088 B, free 176736 B, models 133 used / 133 total, model data 3124344 B`

**32 MiB.** Replay `campaign-08-mips120-32`. 60 s completed.

- Loading peak `0x8cdd0000` (-2,176 KiB) at vblank 30951. GLdc opaque/punch-through/translucent capacity 204/48/168 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cdd5000` (-2,156 KiB) at vblank 31424. GLdc opaque/punch-through/translucent capacity 264/48/204 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 37, 101, 100, 100, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ccbb000, live 9499088 B, free 176736 B, models 133 used / 133 total, model data 3124344 B`

### 9. Sewers (`mips120`)

**16 MiB.** Replay `campaign-09-mips120-16-r2`. 60 s completed.

- Loading peak `0x8cd62000` (-2,616 KiB) at vblank 26281. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cd62000` (-2,616 KiB) at vblank 26932. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 101, 100, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ccfe000, live 9810352 B, free 139904 B, models 128 used / 128 total, model data 3034989 B`

**32 MiB.** Replay `campaign-09-mips120-32-r2`. 60 s completed.

- Loading peak `0x8cd62000` (-2,616 KiB) at vblank 26281. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cd62000` (-2,616 KiB) at vblank 26932. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 101, 100, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ccfe000, live 9810352 B, free 139904 B, models 128 used / 128 total, model data 3034989 B`

### 10. Metropolis (`mips120`)

**16 MiB.** Replay `campaign-10-mips120-16`. Loading failed.

- Loading peak `0x8cfc4000` (-176 KiB) at vblank 28319. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 2212 KB left of 16 MB; video RAM for textures: 3360 KB used, 1598 KB left)`
- `Out of memory. Requested sbrk_base 0x8cffe000, was 0x8cfc4000, diff 237568`

**32 MiB.** Replay `campaign-10-mips120-32`. 60 s completed.

- Loading peak `0x8d1e4000` (+2,000 KiB) at vblank 34559. GLdc opaque/punch-through/translucent capacity 196/72/152 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d1eb000` (+2,028 KiB) at vblank 34925. GLdc opaque/punch-through/translucent capacity 256/72/184 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 27, 101, 101, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8d10b000, live 14085312 B, free 112496 B, models 157 used / 157 total, model data 3746953 B`

### 11. Alley of the Sphinxes (`mips120`)

**16 MiB.** Replay `campaign-11-mips120-16`. Loading failed.

- Loading peak `0x8cfe0000` (-64 KiB) at vblank 27637. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'precaching' 25%  (RAM: 228 KB left of 16 MB; video RAM for textures: 4123 KB used, 835 KB left)`
- `Out of memory. Requested sbrk_base 0x8cfff000, was 0x8cfe0000, diff 126976`

**32 MiB.** Replay `campaign-11-mips120-32`. 60 s completed.

- Loading peak `0x8d110000` (+1,152 KiB) at vblank 30914. GLdc opaque/punch-through/translucent capacity 260/48/256 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d138000` (+1,312 KiB) at vblank 33092. GLdc opaque/punch-through/translucent capacity 460/48/304 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 43, 99, 101, 97, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cfe5000, live 12799712 B, free 193872 B, models 164 used / 164 total, model data 3865961 B`

### 12. Karnak (`mips120`)

**16 MiB.** Replay `campaign-12-mips120-16`. Loading failed.

- Loading peak `0x8cfed000` (-12 KiB) at vblank 18322. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'loading models' 25%  (RAM: 688 KB left of 16 MB; video RAM for textures: 2726 KB used, 2232 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfed000, diff 24576`

**32 MiB.** Replay `campaign-12-mips120-32`. 60 s completed.

- Loading peak `0x8db2c000` (+11,504 KiB) at vblank 39999. GLdc opaque/punch-through/translucent capacity 166/48/124 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8db7b000` (+11,820 KiB) at vblank 41538. GLdc opaque/punch-through/translucent capacity 446/48/200 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 41, 100, 100, 93, 72, 55%.
- `SSDC: world model memory: after entity precache, heap break 8dab4000, live 24069840 B, free 257376 B, models 188 used / 188 total, model data 4243322 B`

### 13. Luxor (`mips120`)

**16 MiB.** Replay `campaign-13-mips120-16`. Loading failed.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 26883. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'creating entities' 50%  (RAM: 100 KB left of 16 MB; video RAM for textures: 3540 KB used, 1418 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`

**32 MiB.** Replay `campaign-13-mips120-32`. 60 s completed.

- Loading peak `0x8d69a000` (+6,824 KiB) at vblank 37712. GLdc opaque/punch-through/translucent capacity 200/48/112 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8d717000` (+7,324 KiB) at vblank 39497. GLdc opaque/punch-through/translucent capacity 332/48/224 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 23, 100, 99, 97, 98, 93%.
- `SSDC: world model memory: after entity precache, heap break 8d5dc000, live 19026784 B, free 221392 B, models 177 used / 177 total, model data 4109858 B`

### 14. Sacred Yards (`mips120`)

**16 MiB.** Replay `campaign-14-mips120-16`. Loading failed.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 26778. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 1056 KB left of 16 MB; video RAM for textures: 3616 KB used, 1342 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 3 KB (3072 bytes) by 8c03c3ac`
  Allocation caller `CStaticArray<long>::Expand(long)` (Engine/Templates/StaticArray.cpp:73 (discriminator 1)).

**32 MiB.** Replay `campaign-14-mips120-32`. 60 s completed.

- Loading peak `0x8d3a9000` (+3,812 KiB) at vblank 34412. GLdc opaque/punch-through/translucent capacity 250/48/176 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8d3a9000` (+3,812 KiB) at vblank 34533. GLdc opaque/punch-through/translucent capacity 250/48/176 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 68, 100, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8d2bc000, live 15766008 B, free 205368 B, models 160 used / 160 total, model data 3902796 B`

### 15. The Great Pyramid (`mips120`)

**16 MiB.** Replay `campaign-15-mips120-16`. Loading failed.

- Loading peak `0x8cfe5000` (-44 KiB) at vblank 34582. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'precaching' 75%  (RAM: 832 KB left of 16 MB; video RAM for textures: 4123 KB used, 835 KB left)`
- `Out of memory. Requested sbrk_base 0x8d015000, was 0x8cfe5000, diff 196608`
- `SSDC: OUT OF MEMORY: new of 193 KB (198144 bytes) by 8c04b724`
  Allocation caller `CStaticArray<ModelPolygonVertex>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 1)).

**32 MiB.** Replay `campaign-15-mips120-32`. 60 s completed.

- Loading peak `0x8d348000` (+3,424 KiB) at vblank 40116. GLdc opaque/punch-through/translucent capacity 338/48/184 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8d36a000` (+3,560 KiB) at vblank 40581. GLdc opaque/punch-through/translucent capacity 426/48/258 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 41, 99, 99, 101, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8d245000, live 15262416 B, free 221536 B, models 182 used / 182 total, model data 5607499 B`

### 1. Hatshepsut (`mips120-lean`)

**16 MiB.** Replay `campaign-01-mips120-lean-16`. 60 s completed.

- Loading peak `0x8cfbc000` (-208 KiB) at vblank 30773. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfc5000` (-172 KiB) at vblank 31971. GLdc opaque/punch-through/translucent capacity 248/8/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 68, 100, 99, 101, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ce2b000, live 11071840 B, free 111312 B, models 121 used / 121 total, model data 2599256 B`

**32 MiB.** Replay `campaign-01-mips120-lean-32`. 60 s completed.

- Loading peak `0x8cfbc000` (-208 KiB) at vblank 30773. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfc5000` (-172 KiB) at vblank 31971. GLdc opaque/punch-through/translucent capacity 248/8/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 68, 100, 99, 101, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ce2b000, live 11071840 B, free 111312 B, models 121 used / 121 total, model data 2599256 B`

### 2. Sand Canyon (`mips120-lean`)

**16 MiB.** Replay `campaign-02-mips120-lean-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 25928. GLdc opaque/punch-through/translucent capacity 268/8/88 KiB. Draw scratch 64 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ceff000, live 11963800 B, free 87704 B, models 110 used / 110 total, model data 2166510 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1028 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips120-lean-32`. 60 s completed.

- Loading peak `0x8d045000` (+340 KiB) at vblank 26067. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d052000` (+392 KiB) at vblank 27945. GLdc opaque/punch-through/translucent capacity 480/8/152 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 60, 101, 99, 99, 98, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ceff000, live 11963800 B, free 87704 B, models 110 used / 110 total, model data 2166510 B`

### 4. Valley of the Kings (`mips120-lean`)

**16 MiB.** Replay `campaign-04-mips120-lean-16`. Loading failed.

- Loading peak `0x8cfea000` (-24 KiB) at vblank 26057. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'loading models' 75%  (RAM: 792 KB left of 16 MB; video RAM for textures: 3205 KB used, 1753 KB left)`
- `Out of memory. Requested sbrk_base 0x8d01d000, was 0x8cfea000, diff 208896`
- `SSDC: OUT OF MEMORY: new of 204 KB (209440 bytes) by 8c03c302`
  GCC LTO merged several four-byte `CStaticArray::New` instantiations at this address, so the concrete element type is ambiguous.

**32 MiB.** Replay `campaign-04-mips120-lean-32`. 60 s completed.

- Loading peak `0x8d69d000` (+6,836 KiB) at vblank 35864. GLdc opaque/punch-through/translucent capacity 544/8/250 KiB. Draw scratch 96 KiB.
- Gameplay peak `0x8d6a5000` (+6,868 KiB) at vblank 36796. GLdc opaque/punch-through/translucent capacity 588/8/294 KiB. Draw scratch 96 KiB.
- Logged simulation speed samples during gameplay 39, 100, 100, 101, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8d4f4000, live 18202520 B, free 95384 B, models 144 used / 144 total, model data 3530956 B`

### 6. Oasis (`mips120-lean`)

**16 MiB.** Replay `campaign-06-mips120-lean-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfe3000` (-52 KiB) at vblank 31012. GLdc opaque/punch-through/translucent capacity 140/40/120 KiB. Draw scratch 128 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cedd000, live 11774712 B, free 137528 B, models 141 used / 141 total, model data 3462696 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1164 KB left of 16 MB; video RAM for textures: 4354 KB used, 604 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfe3000, diff 61440`
- `GLdc: cannot allocate 61472 B for a polygon block`

**32 MiB.** Replay `campaign-06-mips120-lean-32`. 60 s completed.

- Loading peak `0x8d011000` (+132 KiB) at vblank 31145. GLdc opaque/punch-through/translucent capacity 256/40/224 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d026000` (+216 KiB) at vblank 34029. GLdc opaque/punch-through/translucent capacity 216/40/276 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 100, 100, 100, 99, 101, 98%.
- `SSDC: world model memory: after entity precache, heap break 8cedd000, live 11774712 B, free 137528 B, models 141 used / 141 total, model data 3462696 B`

### 10. Metropolis (`mips120-lean`)

**16 MiB.** Replay `campaign-10-mips120-lean-16`. Loading failed.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 29062. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 16 KiB.
- `Last stage: SSDC: loading 'precaching' 0%  (RAM: 2496 KB left of 16 MB; video RAM for textures: 3360 KB used, 1598 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 3 KB (3072 bytes) by 8c03c3ac`
  Allocation caller `CStaticArray<long>::Expand(long)` (Engine/Templates/StaticArray.cpp:73 (discriminator 1)).

**32 MiB.** Replay `campaign-10-mips120-lean-32`. 60 s completed.

- Loading peak `0x8d1d0000` (+1,920 KiB) at vblank 34602. GLdc opaque/punch-through/translucent capacity 212/72/160 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d1d0000` (+1,920 KiB) at vblank 34838. GLdc opaque/punch-through/translucent capacity 164/72/208 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 22, 102, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8d0be000, live 13781776 B, free 100640 B, models 157 used / 157 total, model data 3746953 B`

### 11. Alley of the Sphinxes (`mips120-lean`)

**16 MiB.** Replay `campaign-11-mips120-lean-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfec000` (-16 KiB) at vblank 30712. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cf70000, live 12409336 B, free 105016 B, models 164 used / 164 total, model data 3865961 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 576 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfec000, diff 32768`

**32 MiB.** Replay `campaign-11-mips120-lean-32`. 60 s completed.

- Loading peak `0x8d0df000` (+956 KiB) at vblank 30946. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d0e0000` (+960 KiB) at vblank 31778. GLdc opaque/punch-through/translucent capacity 328/48/240 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 58, 99, 100, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cf70000, live 12409336 B, free 105016 B, models 164 used / 164 total, model data 3865961 B`

### 2. Sand Canyon (`mips120-defer`)

**16 MiB.** Replay `campaign-02-mips120-defer-16`. Failed 1.6 s into initial window.

- Loading peak `0x8cf64000` (-560 KiB) at vblank 24331. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfee000` (-8 KiB) at vblank 24487. GLdc opaque/punch-through/translucent capacity 240/48/96 KiB. Draw scratch 64 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cdf6000, live 10746960 B, free 219104 B, models 71 used / 71 total, model data 1171412 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1892 KB left of 16 MB; video RAM for textures: 3742 KB used, 1216 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfee000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips120-defer-32`. 60 s completed.

- Loading peak `0x8d043000` (+332 KiB) at vblank 24554. GLdc opaque/punch-through/translucent capacity 350/48/188 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d096000` (+664 KiB) at vblank 24866. GLdc opaque/punch-through/translucent capacity 350/48/212 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 5, 81, 86, 95, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cdf6000, live 10746960 B, free 219104 B, models 71 used / 71 total, model data 1171412 B`

### 2. Sand Canyon (`mips120-lean-defer`)

**16 MiB.** Replay `campaign-02-mips120-lean-defer-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfea000` (-24 KiB) at vblank 24520. GLdc opaque/punch-through/translucent capacity 378/8/112 KiB. Draw scratch 80 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cdb4000, live 10476752 B, free 218976 B, models 71 used / 71 total, model data 1171412 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 2160 KB left of 16 MB; video RAM for textures: 3742 KB used, 1216 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfe1000, diff 81920`
- `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfea000, diff 32768`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfee000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips120-lean-defer-32`. 60 s completed.

- Loading peak `0x8d02e000` (+248 KiB) at vblank 24532. GLdc opaque/punch-through/translucent capacity 378/8/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d03e000` (+312 KiB) at vblank 26845. GLdc opaque/punch-through/translucent capacity 460/8/172 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 83, 99, 87, 96, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cdb4000, live 10476752 B, free 218976 B, models 71 used / 71 total, model data 1171412 B`

### 6. Oasis (`mips120-stored`)

**16 MiB.** Replay `campaign-06-mips120-stored-16-r2`. World loaded, failure before gameplay.

- Loading peak `0x8cfee000` (-8 KiB) at vblank 31176. GLdc opaque/punch-through/translucent capacity 96/48/96 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cfa3000, live 12482272 B, free 240976 B, models 141 used / 141 total, model data 3462696 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 372 KB left of 16 MB; video RAM for textures: 4354 KB used, 604 KB left)`
- `Out of memory. Requested sbrk_base 0x8d00d000, was 0x8cfee000, diff 126976`
- `Out of memory. Requested sbrk_base 0x8cffd000, was 0x8cfee000, diff 61440`
- `GLdc: cannot allocate 61472 B for a polygon block`

**32 MiB.** Replay `campaign-06-mips120-stored-32-r2`. 60 s completed.

- Loading peak `0x8d02f000` (+252 KiB) at vblank 31860. GLdc opaque/punch-through/translucent capacity 264/48/216 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d03b000` (+300 KiB) at vblank 32787. GLdc opaque/punch-through/translucent capacity 264/48/228 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 72, 100, 100, 100, 100, 98, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cfa3000, live 12482272 B, free 240976 B, models 141 used / 141 total, model data 3462696 B`

### 2. Sand Canyon (`mips80-lean`)

**16 MiB.** Replay `campaign-02-mips80-lean-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfed000` (-12 KiB) at vblank 25932. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ceb5000, live 11659288 B, free 89112 B, models 110 used / 110 total, model data 1982038 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1324 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfed000, diff 24576`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfed000, diff 28672`
- `Cannot load 'Textures/Computer/Messages/SandCanyon/SandCanyonStart.tex':` `(/cd/1_00c.gro/Textures/Computer/Messages/SandCanyon/SandCanyonStart.tex) Cannot init inflation - ZLIB error: Z_MEM_ERROR     - (null)`

**32 MiB.** Replay `campaign-02-mips80-lean-32`. 60 s completed.

- Loading peak `0x8cffb000` (+44 KiB) at vblank 26065. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d00d000` (+116 KiB) at vblank 27898. GLdc opaque/punch-through/translucent capacity 428/8/204 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 81, 100, 99, 96, 99, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ceb5000, live 11659288 B, free 89112 B, models 110 used / 110 total, model data 1982038 B`

### 2. Sand Canyon (`mips80-lean-stored`)

**16 MiB.** Replay `campaign-02-mips80-lean-stored-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfee000` (-8 KiB) at vblank 26711. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ceb5000, live 11659272 B, free 89128 B, models 110 used / 110 total, model data 1982038 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1324 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfee000, diff 8192`
- `GLdc: cannot allocate 12320 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips80-lean-stored-32`. 60 s completed.

- Loading peak `0x8cff0000` (+0 KiB) at vblank 26808. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d000000` (+64 KiB) at vblank 28544. GLdc opaque/punch-through/translucent capacity 472/8/160 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 62, 100, 100, 98, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ceb5000, live 11659272 B, free 89128 B, models 110 used / 110 total, model data 1982038 B`

### 6. Oasis (`mips80-lean-stored`)

**16 MiB.** Replay `campaign-06-mips80-lean-stored-16`. 60 s completed.

- Loading peak `0x8cfb5000` (-236 KiB) at vblank 31900. GLdc opaque/punch-through/translucent capacity 256/40/224 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cfce000` (-136 KiB) at vblank 34712. GLdc opaque/punch-through/translucent capacity 272/40/220 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 75, 100, 100, 100, 100, 97%.
- `SSDC: world model memory: after entity precache, heap break 8ce81000, live 11398256 B, free 137152 B, models 141 used / 141 total, model data 3233608 B`

**32 MiB.** Replay `campaign-06-mips80-lean-stored-32`. 60 s completed.

- Loading peak `0x8cfb5000` (-236 KiB) at vblank 31900. GLdc opaque/punch-through/translucent capacity 256/40/224 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cfce000` (-136 KiB) at vblank 34712. GLdc opaque/punch-through/translucent capacity 272/40/220 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 75, 100, 100, 100, 100, 97%.
- `SSDC: world model memory: after entity precache, heap break 8ce81000, live 11398256 B, free 137152 B, models 141 used / 141 total, model data 3233608 B`

### 2. Sand Canyon (`mips80-lean-stored-defer`)

**16 MiB.** Replay `campaign-02-mips80-lean-stored-defer-16`. Failed 12.1 s into gameplay.

- Loading peak `0x8cfd9000` (-92 KiB) at vblank 25301. GLdc opaque/punch-through/translucent capacity 378/8/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfea000` (-24 KiB) at vblank 25415. GLdc opaque/punch-through/translucent capacity 378/8/220 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 55%.
- `SSDC: world model memory: after entity precache, heap break 8cd6e000, live 10186944 B, free 222064 B, models 71 used / 71 total, model data 994776 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 2460 KB left of 16 MB; video RAM for textures: 3742 KB used, 1216 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfea000, diff 32768`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c87b0`
  Allocation caller `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1025).

**32 MiB.** Replay `campaign-02-mips80-lean-stored-defer-32`. 60 s completed.

- Loading peak `0x8cfd9000` (-92 KiB) at vblank 25301. GLdc opaque/punch-through/translucent capacity 378/8/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cff5000` (+20 KiB) at vblank 27215. GLdc opaque/punch-through/translucent capacity 428/8/204 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 55, 97, 83, 99, 99, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cd6e000, live 10186944 B, free 222064 B, models 71 used / 71 total, model data 994776 B`

### 2. Sand Canyon (`mips80-lean-stored-audio-defer`)

**16 MiB.** Replay `campaign-02-mips80-lean-stored-audio-defer-16`. Failed 15.1 s into gameplay.

- Loading peak `0x8cfe4000` (-48 KiB) at vblank 25243. GLdc opaque/punch-through/translucent capacity 378/8/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 26467. GLdc opaque/punch-through/translucent capacity 412/8/220 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 64%.
- `SSDC: world model memory: after entity precache, heap break 8cd6e000, live 10186872 B, free 222136 B, models 71 used / 71 total, model data 994776 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 2460 KB left of 16 MB; video RAM for textures: 3742 KB used, 1216 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 20 KB (21136 bytes) by 8c1c87d8`
  Allocation caller `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1031).

**32 MiB.** Replay `campaign-02-mips80-lean-stored-audio-defer-32`. 60 s completed.

- Loading peak `0x8cfe4000` (-48 KiB) at vblank 25254. GLdc opaque/punch-through/translucent capacity 378/8/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cff3000` (+12 KiB) at vblank 26775. GLdc opaque/punch-through/translucent capacity 412/8/220 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 61, 97, 87, 96, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cd6e000, live 10186848 B, free 222160 B, models 71 used / 71 total, model data 994776 B`

### 2. Sand Canyon (`mips60-lean-stored`)

**16 MiB.** Replay `campaign-02-mips60-lean-stored-16`. 60 s completed.

- Loading peak `0x8cfdc000` (-80 KiB) at vblank 26808. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfeb000` (-20 KiB) at vblank 28512. GLdc opaque/punch-through/translucent capacity 480/8/152 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 62, 100, 99, 99, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cea1000, live 11579040 B, free 87440 B, models 110 used / 110 total, model data 1937274 B`

**32 MiB.** Replay `campaign-02-mips60-lean-stored-32`. 60 s completed.

- Loading peak `0x8cfdc000` (-80 KiB) at vblank 26811. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cff3000` (+12 KiB) at vblank 28574. GLdc opaque/punch-through/translucent capacity 476/8/156 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 61, 101, 99, 98, 99, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cea1000, live 11578904 B, free 87576 B, models 110 used / 110 total, model data 1937274 B`

### 1. Hatshepsut (`mips120-wav-window`)

**16 MiB.** Replay `campaign-01-mips120-wav-window-16`. 60 s completed.

- Loading peak `0x8cfbc000` (-208 KiB) at vblank 29900. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfbc000` (-208 KiB) at vblank 30021. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 100, 100, 97%.
- `SSDC: world model memory: after entity precache, heap break 8ce2b000, live 11072336 B, free 110784 B, models 121 used / 121 total, model data 2599256 B`

**32 MiB.** Replay `campaign-01-mips120-wav-window-32`. 60 s completed.

- Loading peak `0x8cfbc000` (-208 KiB) at vblank 29900. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfbc000` (-208 KiB) at vblank 30021. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 100, 100, 97%.
- `SSDC: world model memory: after entity precache, heap break 8ce2b000, live 11072336 B, free 110784 B, models 121 used / 121 total, model data 2599256 B`

### 2. Sand Canyon (`mips120-wav-window`)

**16 MiB.** Replay `campaign-02-mips120-wav-window-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 25259. GLdc opaque/punch-through/translucent capacity 268/8/88 KiB. Draw scratch 64 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ceff000, live 11963824 B, free 87648 B, models 110 used / 110 total, model data 2166510 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1028 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips120-wav-window-32`. 60 s completed.

- Loading peak `0x8d045000` (+340 KiB) at vblank 25398. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d058000` (+416 KiB) at vblank 27426. GLdc opaque/punch-through/translucent capacity 476/8/156 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 92, 100, 100, 96, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ceff000, live 11963824 B, free 87648 B, models 110 used / 110 total, model data 2166510 B`

### 2. Sand Canyon (`mips80-wav-window`)

**16 MiB.** Replay `campaign-02-mips80-wav-window-16`. 60 s completed.

- Loading peak `0x8cfd9000` (-92 KiB) at vblank 24746. GLdc opaque/punch-through/translucent capacity 378/8/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfed000` (-12 KiB) at vblank 27062. GLdc opaque/punch-through/translucent capacity 452/8/180 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 52, 96, 86, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cd6e000, live 10186936 B, free 222040 B, models 71 used / 71 total, model data 994776 B`

**32 MiB.** Replay `campaign-02-mips80-wav-window-32`. 60 s completed.

- Loading peak `0x8cfd9000` (-92 KiB) at vblank 24746. GLdc opaque/punch-through/translucent capacity 378/8/196 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfed000` (-12 KiB) at vblank 27062. GLdc opaque/punch-through/translucent capacity 452/8/180 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 52, 96, 86, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cd6e000, live 10186936 B, free 222040 B, models 71 used / 71 total, model data 994776 B`

### 1. Hatshepsut (`mips120-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-01-mips120-modelrefs-wav-window-16`. 60 s completed.

- Loading peak `0x8cf8b000` (-404 KiB) at vblank 29912. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf8b000` (-404 KiB) at vblank 30033. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 101, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cdfb000, live 10876648 B, free 107528 B, models 121 used / 121 total, model data 2599256 B`

**32 MiB.** Replay `campaign-01-mips120-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8cf8b000` (-404 KiB) at vblank 29912. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf8b000` (-404 KiB) at vblank 30033. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 101, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cdfb000, live 10876648 B, free 107528 B, models 121 used / 121 total, model data 2599256 B`

### 2. Sand Canyon (`mips120-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-02-mips120-modelrefs-wav-window-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfed000` (-12 KiB) at vblank 25262. GLdc opaque/punch-through/translucent capacity 366/8/112 KiB. Draw scratch 80 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ced3000, live 11781312 B, free 87600 B, models 110 used / 110 total, model data 2166510 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1204 KB left of 16 MB; video RAM for textures: 3898 KB used, 1060 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfed000, diff 12288`
- `GLdc: cannot allocate 12320 B for a polygon block`

**32 MiB.** Replay `campaign-02-mips120-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8d018000` (+160 KiB) at vblank 25400. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d01d000` (+180 KiB) at vblank 27288. GLdc opaque/punch-through/translucent capacity 484/8/148 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 93, 100, 97, 100, 98, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ced3000, live 11781312 B, free 87600 B, models 110 used / 110 total, model data 2166510 B`

### 5. Moon Mountains (`mips120-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-05-mips120-modelrefs-wav-window-16`. 60 s completed.

- Loading peak `0x8ce70000` (-1,536 KiB) at vblank 28293. GLdc opaque/punch-through/translucent capacity 256/8/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8ce70000` (-1,536 KiB) at vblank 28415. GLdc opaque/punch-through/translucent capacity 256/8/176 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 14, 100, 101, 100, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cd3c000, live 10092672 B, free 109168 B, models 123 used / 123 total, model data 2908161 B`

**32 MiB.** Replay `campaign-05-mips120-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8ce70000` (-1,536 KiB) at vblank 28293. GLdc opaque/punch-through/translucent capacity 256/8/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8ce70000` (-1,536 KiB) at vblank 28415. GLdc opaque/punch-through/translucent capacity 256/8/176 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 14, 100, 101, 100, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cd3c000, live 10092672 B, free 109168 B, models 123 used / 123 total, model data 2908161 B`

### 7. Dunes (`mips120-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-07-mips120-modelrefs-wav-window-16`. 60 s completed.

- Loading peak `0x8cdaf000` (-2,308 KiB) at vblank 28260. GLdc opaque/punch-through/translucent capacity 252/8/216 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cdcf000` (-2,180 KiB) at vblank 28734. GLdc opaque/punch-through/translucent capacity 264/8/360 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 39, 101, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc60000, live 9177280 B, free 123440 B, models 134 used / 134 total, model data 3125042 B`

**32 MiB.** Replay `campaign-07-mips120-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8cdaf000` (-2,308 KiB) at vblank 28260. GLdc opaque/punch-through/translucent capacity 252/8/216 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cdcf000` (-2,180 KiB) at vblank 28734. GLdc opaque/punch-through/translucent capacity 264/8/360 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 39, 101, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc60000, live 9177280 B, free 123440 B, models 134 used / 134 total, model data 3125042 B`

### 8. Suburbs (`mips120-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-08-mips120-modelrefs-wav-window-16`. 60 s completed.

- Loading peak `0x8cd77000` (-2,532 KiB) at vblank 30388. GLdc opaque/punch-through/translucent capacity 204/32/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cd7c000` (-2,512 KiB) at vblank 31457. GLdc opaque/punch-through/translucent capacity 212/32/264 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 60, 101, 99, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc26000, live 8947376 B, free 115776 B, models 133 used / 133 total, model data 3124344 B`

**32 MiB.** Replay `campaign-08-mips120-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8cd77000` (-2,532 KiB) at vblank 30388. GLdc opaque/punch-through/translucent capacity 204/32/176 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cd7c000` (-2,512 KiB) at vblank 31457. GLdc opaque/punch-through/translucent capacity 212/32/264 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 60, 101, 99, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc26000, live 8947376 B, free 115776 B, models 133 used / 133 total, model data 3124344 B`

### 9. Sewers (`mips120-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-09-mips120-modelrefs-wav-window-16`. 60 s completed.

- Loading peak `0x8cd02000` (-3,000 KiB) at vblank 26080. GLdc opaque/punch-through/translucent capacity 112/8/124 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cd02000` (-3,000 KiB) at vblank 26260. GLdc opaque/punch-through/translucent capacity 112/8/124 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 101, 100, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc1c000, live 8917080 B, free 105112 B, models 128 used / 128 total, model data 3034989 B`

**32 MiB.** Replay `campaign-09-mips120-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8cd02000` (-3,000 KiB) at vblank 26080. GLdc opaque/punch-through/translucent capacity 112/8/124 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cd02000` (-3,000 KiB) at vblank 26260. GLdc opaque/punch-through/translucent capacity 112/8/124 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 101, 100, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc1c000, live 8917080 B, free 105112 B, models 128 used / 128 total, model data 3034989 B`

### 2. Sand Canyon (`mips80-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-02-mips80-modelrefs-wav-window-16`. 60 s completed.

- Loading peak `0x8cfc9000` (-156 KiB) at vblank 26145. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfdf000` (-68 KiB) at vblank 27893. GLdc opaque/punch-through/translucent capacity 460/8/172 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 88, 100, 95, 102, 98, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ce8f000, live 11499656 B, free 90728 B, models 110 used / 110 total, model data 1982038 B`

**32 MiB.** Replay `campaign-02-mips80-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8cfc9000` (-156 KiB) at vblank 26145. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfdf000` (-68 KiB) at vblank 27893. GLdc opaque/punch-through/translucent capacity 460/8/172 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 88, 100, 95, 102, 98, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ce8f000, live 11499656 B, free 90728 B, models 110 used / 110 total, model data 1982038 B`

### 6. Oasis (`mips80-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-06-mips80-modelrefs-wav-window-16`. 60 s completed.

- Loading peak `0x8cf74000` (-496 KiB) at vblank 31224. GLdc opaque/punch-through/translucent capacity 256/40/224 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf8d000` (-396 KiB) at vblank 34046. GLdc opaque/punch-through/translucent capacity 256/40/236 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 100, 100, 100, 100, 100, 97%.
- `SSDC: world model memory: after entity precache, heap break 8ce41000, live 11135600 B, free 135296 B, models 141 used / 141 total, model data 3233608 B`

**32 MiB.** Replay `campaign-06-mips80-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8cf74000` (-496 KiB) at vblank 31224. GLdc opaque/punch-through/translucent capacity 256/40/224 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8cf8d000` (-396 KiB) at vblank 34046. GLdc opaque/punch-through/translucent capacity 256/40/236 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 100, 100, 100, 100, 100, 97%.
- `SSDC: world model memory: after entity precache, heap break 8ce41000, live 11135600 B, free 135296 B, models 141 used / 141 total, model data 3233608 B`

### 11. Alley of the Sphinxes (`mips80-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-11-mips80-modelrefs-wav-window-16`. Failed 0.2 s into initial window.

- Loading peak `0x8cf6b000` (-532 KiB) at vblank 30868. GLdc opaque/punch-through/translucent capacity 56/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfec000` (-16 KiB) at vblank 30894. GLdc opaque/punch-through/translucent capacity 230/48/176 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 2%.
- `SSDC: world model memory: after entity precache, heap break 8ceb5000, live 11652488 B, free 93544 B, models 164 used / 164 total, model data 3585061 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1324 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfec000, diff 32768`
- `GLdc: cannot allocate 30752 B for a polygon block`

**32 MiB.** Replay `campaign-11-mips80-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8d01e000` (+184 KiB) at vblank 30980. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d028000` (+224 KiB) at vblank 31853. GLdc opaque/punch-through/translucent capacity 316/48/252 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 67, 100, 101, 98, 100, 98%.
- `SSDC: world model memory: after entity precache, heap break 8ceb5000, live 11652488 B, free 93544 B, models 164 used / 164 total, model data 3585061 B`

### 11. Alley of the Sphinxes (`mips60-modelrefs-wav-window`)

**16 MiB.** Replay `campaign-11-mips60-modelrefs-wav-window-16`. Failed 0.3 s into initial window.

- Loading peak `0x8cf49000` (-668 KiB) at vblank 30869. GLdc opaque/punch-through/translucent capacity 56/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfed000` (-12 KiB) at vblank 30899. GLdc opaque/punch-through/translucent capacity 268/48/256 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 2%.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506072 B, free 96600 B, models 164 used / 164 total, model data 3495141 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1464 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfed000, diff 32768`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 1 KB (1456 bytes) by 8c0bad34`
  Allocation caller `CClientInterface::Send(void const*, long, long)` (Engine/Network/ClientInterface.cpp:138).
- `Cannot load message'Data/Messages/Background/AlleyOfSphinxesStart.txt': (/cd/1_00c.gro/Data/Messages/Background/AlleyOfSphinxesStart.txt) Cannot init inflation - ZLIB error: Z_MEM_ERROR     - (null)`

**32 MiB.** Replay `campaign-11-mips60-modelrefs-wav-window-32`. 60 s completed.

- Loading peak `0x8cffa000` (+40 KiB) at vblank 30980. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d004000` (+80 KiB) at vblank 31851. GLdc opaque/punch-through/translucent capacity 308/48/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 67, 100, 99, 99, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506072 B, free 96600 B, models 164 used / 164 total, model data 3495141 B`

### 3. Tomb of Ramses (`mips80-modelrefs-wav-window-defer`)

**16 MiB.** Replay `campaign-03-mips80-modelrefs-wav-window-defer-16-r2`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 21457. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 16 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cf94000, live 12626424 B, free 33016 B, models 73 used / 73 total, model data 1125210 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 328 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 2 KB (2200 bytes) by 8c05129a`
  Allocation caller `CModelData::Read_t(CTStream*)` (:?).

**32 MiB.** Replay `campaign-03-mips80-modelrefs-wav-window-defer-32-r2`. 60 s completed.

- Loading peak `0x8d171000` (+1,540 KiB) at vblank 24119. GLdc opaque/punch-through/translucent capacity 142/8/160 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d1e8000` (+2,016 KiB) at vblank 26268. GLdc opaque/punch-through/translucent capacity 234/8/324 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 77, 98, 93, 44, 102, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cf94000, live 12626424 B, free 33016 B, models 73 used / 73 total, model data 1125210 B`

### 10. Metropolis (`mips80-modelrefs-wav-window-defer`)

**16 MiB.** Replay `campaign-10-mips80-modelrefs-wav-window-defer-16-r2`. Failed 35.6 s into initial window.

- Loading peak `0x8ce6c000` (-1,552 KiB) at vblank 29786. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 31924. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 2, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8cd19000, live 9991384 B, free 67096 B, models 87 used / 87 total, model data 1341040 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 2632 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfef000, diff 20480`
- `SSDC: OUT OF MEMORY: new of 74 KB (75780 bytes) by 8c0788b6`
  Allocation caller `CDynamicStackArray<CScreenPolygon>::Push()` (Engine/Templates/DynamicStackArray.cpp:69).

**32 MiB.** Replay `campaign-10-mips80-modelrefs-wav-window-defer-32-r2`. 60 s completed.

- Loading peak `0x8d0b6000` (+792 KiB) at vblank 32199. GLdc opaque/punch-through/translucent capacity 212/72/160 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d110000` (+1,152 KiB) at vblank 32970. GLdc opaque/punch-through/translucent capacity 220/72/188 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 79, 95, 97, 95, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cd19000, live 9991384 B, free 67096 B, models 87 used / 87 total, model data 1341040 B`

### 11. Alley of the Sphinxes (`mips80-modelrefs-wav-window-defer`)

**16 MiB.** Replay `campaign-11-mips80-modelrefs-wav-window-defer-16-r2`. Failed 10.2 s into initial window.

- Loading peak `0x8cfc6000` (-168 KiB) at vblank 28511. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 29574. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16%.
- `SSDC: world model memory: after entity precache, heap break 8cb6e000, live 8210184 B, free 99304 B, models 87 used / 87 total, model data 1195143 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 4640 KB left of 16 MB; video RAM for textures: 3215 KB used, 1743 KB left)`
- `Out of memory. Requested sbrk_base 0x8d007000, was 0x8cfef000, diff 98304`

**32 MiB.** Replay `campaign-11-mips80-modelrefs-wav-window-defer-32-r2`. 60 s completed.

- Loading peak `0x8cfc6000` (-168 KiB) at vblank 28511. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d037000` (+284 KiB) at vblank 29613. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16, 71, 81, 99, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cb6e000, live 8210184 B, free 99304 B, models 87 used / 87 total, model data 1195143 B`

### 11. Alley of the Sphinxes (`mips60-modelrefs-wav-window-defer`)

**16 MiB.** Replay `campaign-11-mips60-modelrefs-wav-window-defer-16`. Failed 10.4 s into initial window.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28511. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfe5000` (-44 KiB) at vblank 29605. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094608 B, free 100192 B, models 87 used / 87 total, model data 1123439 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 4752 KB left of 16 MB; video RAM for textures: 3215 KB used, 1743 KB left)`
- `Out of memory. Requested sbrk_base 0x8d015000, was 0x8cfe5000, diff 196608`

**32 MiB.** Replay `campaign-11-mips60-modelrefs-wav-window-defer-32`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28511. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d015000` (+148 KiB) at vblank 29613. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16, 71, 80, 95, 86, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094608 B, free 100192 B, models 87 used / 87 total, model data 1123439 B`

### 11. Alley of the Sphinxes (`mips60-modelrefs-wav-window-stored-message`)

**16 MiB.** Replay `campaign-11-mips60-modelrefs-wav-window-stored-message-16`. Failed 0.4 s into initial window.

- Loading peak `0x8cf49000` (-668 KiB) at vblank 30899. GLdc opaque/punch-through/translucent capacity 56/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 30932. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506328 B, free 96344 B, models 164 used / 164 total, model data 3495141 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1464 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 1 KB (1456 bytes) by 8c0bad34`
  Allocation caller `CClientInterface::Send(void const*, long, long)` (Engine/Network/ClientInterface.cpp:138).

**32 MiB.** Replay `campaign-11-mips60-modelrefs-wav-window-stored-message-32`. 60 s completed.

- Loading peak `0x8cff9000` (+36 KiB) at vblank 31107. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d004000` (+80 KiB) at vblank 31881. GLdc opaque/punch-through/translucent capacity 308/48/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 63, 100, 100, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506328 B, free 96344 B, models 164 used / 164 total, model data 3495141 B`

### 1. Hatshepsut (`mips120-zip-window`)

**16 MiB.** Replay `campaign-01-mips120-zip-window-16`. 60 s completed.

- Loading peak `0x8cf8b000` (-404 KiB) at vblank 29906. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf91000` (-380 KiB) at vblank 31060. GLdc opaque/punch-through/translucent capacity 248/8/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 100, 101, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cdfd000, live 10876392 B, free 115752 B, models 121 used / 121 total, model data 2599256 B`

**32 MiB.** Replay `campaign-01-mips120-zip-window-32`. 60 s completed.

- Loading peak `0x8cf8b000` (-404 KiB) at vblank 29906. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf91000` (-380 KiB) at vblank 31060. GLdc opaque/punch-through/translucent capacity 248/8/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 100, 101, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cdfd000, live 10876392 B, free 115752 B, models 121 used / 121 total, model data 2599256 B`

### 11. Alley of the Sphinxes (`mips60-zip-window`)

**16 MiB.** Replay `campaign-11-mips60-zip-window-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 30894. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506296 B, free 96152 B, models 164 used / 164 total, model data 3495141 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1464 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfef000, diff 20480`

**32 MiB.** Replay `campaign-11-mips60-zip-window-32`. 60 s completed.

- Loading peak `0x8cff9000` (+36 KiB) at vblank 31073. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d009000` (+100 KiB) at vblank 33308. GLdc opaque/punch-through/translucent capacity 324/40/240 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 29, 99, 100, 99, 100, 98%.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506296 B, free 96152 B, models 164 used / 164 total, model data 3495141 B`

### 11. Alley of the Sphinxes (`mips60-zip-window-defer`)

**16 MiB.** Replay `campaign-11-mips60-zip-window-defer-16`. Failed 10.4 s into initial window.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfe0000` (-64 KiB) at vblank 29599. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094616 B, free 99960 B, models 87 used / 87 total, model data 1123439 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 4752 KB left of 16 MB; video RAM for textures: 3215 KB used, 1743 KB left)`
- `Out of memory. Requested sbrk_base 0x8d010000, was 0x8cfe0000, diff 196608`

**32 MiB.** Replay `campaign-11-mips60-zip-window-defer-32`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d010000` (+128 KiB) at vblank 29607. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 70, 79, 100, 82, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094616 B, free 99960 B, models 87 used / 87 total, model data 1123439 B`

### 1. Hatshepsut (`mips120-v3frames`)

**16 MiB.** Replay `campaign-01-mips120-v3frames-16`. 60 s completed.

- Loading peak `0x8cf89000` (-412 KiB) at vblank 29912. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf8f000` (-388 KiB) at vblank 31066. GLdc opaque/punch-through/translucent capacity 256/8/252 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 101, 98, 91%.
- `SSDC: world model memory: after entity precache, heap break 8cdfb000, live 10876168 B, free 107752 B, models 121 used / 121 total, model data 2599256 B`

**32 MiB.** Replay `campaign-01-mips120-v3frames-32`. 60 s completed.

- Loading peak `0x8cf89000` (-412 KiB) at vblank 29912. GLdc opaque/punch-through/translucent capacity 248/8/208 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf8f000` (-388 KiB) at vblank 31066. GLdc opaque/punch-through/translucent capacity 256/8/252 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 53, 100, 99, 101, 98, 91%.
- `SSDC: world model memory: after entity precache, heap break 8cdfb000, live 10876168 B, free 107752 B, models 121 used / 121 total, model data 2599256 B`

### 11. Alley of the Sphinxes (`mips60-v3frames`)

**16 MiB.** Replay `campaign-11-mips60-v3frames-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 30896. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506048 B, free 96368 B, models 164 used / 164 total, model data 3495141 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1464 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfec000, diff 32768`
- `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfef000, diff 12288`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `Cannot load message'Data/Messages/Background/AlleyOfSphinxesStart.txt': (/cd/1_00c.gro/Data/Messages/Background/AlleyOfSphinxesStart.txt) Cannot init inflation - ZLIB error: Z_MEM_ERROR     - (null)`

**32 MiB.** Replay `campaign-11-mips60-v3frames-32`. 60 s completed.

- Loading peak `0x8cffa000` (+40 KiB) at vblank 30976. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d00a000` (+104 KiB) at vblank 33277. GLdc opaque/punch-through/translucent capacity 332/40/232 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 29, 99, 100, 99, 100, 98%.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506048 B, free 96368 B, models 164 used / 164 total, model data 3495141 B`

### 11. Alley of the Sphinxes (`mips60-v3frames-defer`)

**16 MiB.** Replay `campaign-11-mips60-v3frames-defer-16`. Failed 10.2 s into initial window.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfcd000` (-140 KiB) at vblank 29568. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094416 B, free 100128 B, models 87 used / 87 total, model data 1123439 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 4752 KB left of 16 MB; video RAM for textures: 3215 KB used, 1743 KB left)`
- `Out of memory. Requested sbrk_base 0x8cffd000, was 0x8cfcd000, diff 196608`

**32 MiB.** Replay `campaign-11-mips60-v3frames-defer-32`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cffd000` (+52 KiB) at vblank 29599. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 69, 81, 97, 84, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094416 B, free 100128 B, models 87 used / 87 total, model data 1123439 B`

### 11. Alley of the Sphinxes (`mips60-v3frames-zip-defer`)

**16 MiB.** Replay `campaign-11-mips60-v3frames-zip-defer-16`. Failed 10.2 s into initial window.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfc8000` (-160 KiB) at vblank 29562. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094600 B, free 99784 B, models 87 used / 87 total, model data 1123439 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 4752 KB left of 16 MB; video RAM for textures: 3215 KB used, 1743 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff8000, was 0x8cfc8000, diff 196608`

**32 MiB.** Replay `campaign-11-mips60-v3frames-zip-defer-32`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cff8000` (+32 KiB) at vblank 29599. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 69, 81, 99, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094600 B, free 99784 B, models 87 used / 87 total, model data 1123439 B`

### 11. Alley of the Sphinxes (`mips60-projectile-v4`)

**16 MiB.** Replay `campaign-11-mips60-projectile-v4-16`. Failed 0.3 s into initial window.

- Loading peak `0x8cf49000` (-668 KiB) at vblank 30851. GLdc opaque/punch-through/translucent capacity 56/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 30883. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 2%.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506576 B, free 96096 B, models 164 used / 164 total, model data 3495141 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1464 KB left of 16 MB; video RAM for textures: 4149 KB used, 809 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff5000, was 0x8cfed000, diff 32768`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 1 KB (1456 bytes) by 8c0bad34`
  Allocation caller `CClientInterface::Send(void const*, long, long)` (Engine/Network/ClientInterface.cpp:138).
- `Cannot load message'Data/Messages/Background/AlleyOfSphinxesStart.txt': (/cd/1_00c.gro/Data/Messages/Background/AlleyOfSphinxesStart.txt) Cannot init inflation - ZLIB error: Z_MEM_ERROR     - (null)`

**32 MiB.** Replay `campaign-11-mips60-projectile-v4-32`. 60 s completed.

- Loading peak `0x8cffa000` (+40 KiB) at vblank 30962. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d005000` (+84 KiB) at vblank 31856. GLdc opaque/punch-through/translucent capacity 308/48/260 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 70, 100, 100, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce92000, live 11506576 B, free 96096 B, models 164 used / 164 total, model data 3495141 B`

### 11. Alley of the Sphinxes (`mips60-projectile-v4-defer`)

**16 MiB.** Replay `campaign-11-mips60-projectile-v4-defer-16`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28501. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfce000` (-136 KiB) at vblank 29571. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 80, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094776 B, free 100024 B, models 87 used / 87 total, model data 1123439 B`

**32 MiB.** Replay `campaign-11-mips60-projectile-v4-defer-32`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28501. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfce000` (-136 KiB) at vblank 29571. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 80, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094776 B, free 100024 B, models 87 used / 87 total, model data 1123439 B`

### 1. Hatshepsut (`mips60-projectile-v4-startup`)

**16 MiB.** Replay `campaign-01-mips60-projectile-v4-startup-16`. 60 s completed.

- Loading peak `0x8ce57000` (-1,636 KiB) at vblank 26977. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce63000` (-1,588 KiB) at vblank 27333. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 22, 101, 65, 84, 101, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc41000, live 9131360 B, free 42384 B, models 87 used / 87 total, model data 1295678 B`

**32 MiB.** Replay `campaign-01-mips60-projectile-v4-startup-32`. 60 s completed.

- Loading peak `0x8ce57000` (-1,636 KiB) at vblank 26977. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce63000` (-1,588 KiB) at vblank 27333. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 22, 101, 65, 84, 101, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc41000, live 9131360 B, free 42384 B, models 87 used / 87 total, model data 1295678 B`

### 3. Tomb of Ramses (`mips60-projectile-v4-startup`)

**16 MiB.** Replay `campaign-03-mips60-projectile-v4-startup-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfee000` (-8 KiB) at vblank 21456. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 16 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cf87000, live 12576224 B, free 29968 B, models 73 used / 73 total, model data 1094062 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 380 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfee000, diff 24576`

**32 MiB.** Replay `campaign-03-mips60-projectile-v4-startup-32`. 60 s completed.

- Loading peak `0x8d161000` (+1,476 KiB) at vblank 24116. GLdc opaque/punch-through/translucent capacity 142/8/160 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d1bd000` (+1,844 KiB) at vblank 24670. GLdc opaque/punch-through/translucent capacity 206/8/328 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 77, 98, 100, 100, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cf87000, live 12576224 B, free 29968 B, models 73 used / 73 total, model data 1094062 B`

### 10. Metropolis (`mips60-projectile-v4-startup`)

**16 MiB.** Replay `campaign-10-mips60-projectile-v4-startup-16`. Failed 35.6 s into initial window.

- Loading peak `0x8ce55000` (-1,644 KiB) at vblank 29785. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfea000` (-24 KiB) at vblank 31986. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 2, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8cd05000, live 9912256 B, free 64304 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 2720 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfea000, diff 28672`
- `SSDC: OUT OF MEMORY: new of 25 KB (26048 bytes) by 8c083bb0`
  Allocation caller `CAnyProjection3D::operator->()` (Engine/Math/Projection.h:726).

**32 MiB.** Replay `campaign-10-mips60-projectile-v4-startup-32`. 60 s completed.

- Loading peak `0x8d0a6000` (+728 KiB) at vblank 32010. GLdc opaque/punch-through/translucent capacity 212/72/160 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d0fa000` (+1,064 KiB) at vblank 33978. GLdc opaque/punch-through/translucent capacity 220/72/188 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 74, 0, 81, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cd05000, live 9912256 B, free 64304 B, models 87 used / 87 total, model data 1292792 B`

### 11. Alley of the Sphinxes (`mips60-projectile-v4-startup`)

**16 MiB.** Replay `campaign-11-mips60-projectile-v4-startup-16`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28501. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfce000` (-136 KiB) at vblank 29571. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 80, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094776 B, free 100024 B, models 87 used / 87 total, model data 1123439 B`

**32 MiB.** Replay `campaign-11-mips60-projectile-v4-startup-32`. 60 s completed.

- Loading peak `0x8cfa6000` (-296 KiB) at vblank 28501. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfce000` (-136 KiB) at vblank 29571. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 80, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb52000, live 8094776 B, free 100024 B, models 87 used / 87 total, model data 1123439 B`

### 1. Hatshepsut (`mips60-shadow-rectangles`)

**16 MiB.** Replay `campaign-01-mips60-shadow-rectangles-16`. 60 s completed.

- Loading peak `0x8ce36000` (-1,768 KiB) at vblank 26980. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce42000` (-1,720 KiB) at vblank 27336. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 22, 101, 65, 85, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc1b000, live 8976496 B, free 40832 B, models 87 used / 87 total, model data 1295678 B`

**32 MiB.** Replay `campaign-01-mips60-shadow-rectangles-32`. 60 s completed.

- Loading peak `0x8ce36000` (-1,768 KiB) at vblank 26980. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce42000` (-1,720 KiB) at vblank 27336. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 22, 101, 65, 85, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc1b000, live 8976496 B, free 40832 B, models 87 used / 87 total, model data 1295678 B`

### 3. Tomb of Ramses (`mips60-shadow-rectangles`)

**16 MiB.** Replay `campaign-03-mips60-shadow-rectangles-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfe6000` (-40 KiB) at vblank 23303. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 16 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cf20000, live 12153328 B, free 30208 B, models 73 used / 73 total, model data 1094062 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 792 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff9000, was 0x8cfe6000, diff 77824`
- `SSDC: OUT OF MEMORY: new of 89 KB (91760 bytes) by 8c03bb3a`
  The symbol resolves to `CStaticArray<CActiveSector>::New`. The concrete caller has not been isolated from LTO folding.

**32 MiB.** Replay `campaign-03-mips60-shadow-rectangles-32`. 60 s completed.

- Loading peak `0x8d0fa000` (+1,064 KiB) at vblank 24119. GLdc opaque/punch-through/translucent capacity 142/8/160 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d169000` (+1,508 KiB) at vblank 26268. GLdc opaque/punch-through/translucent capacity 210/8/324 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 77, 98, 93, 44, 102, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cf20000, live 12153328 B, free 30208 B, models 73 used / 73 total, model data 1094062 B`

### 10. Metropolis (`mips60-shadow-rectangles`)

**16 MiB.** Replay `campaign-10-mips60-shadow-rectangles-16`. Failed 35.8 s into initial window.

- Loading peak `0x8ce3e000` (-1,736 KiB) at vblank 29784. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 31994. GLdc opaque/punch-through/translucent capacity 40/40/32 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 2, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8ccee000, live 9816088 B, free 65496 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 2812 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-10-mips60-shadow-rectangles-32`. 60 s completed.

- Loading peak `0x8d08e000` (+632 KiB) at vblank 32009. GLdc opaque/punch-through/translucent capacity 212/72/160 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d0a1000` (+708 KiB) at vblank 32951. GLdc opaque/punch-through/translucent capacity 220/72/188 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 91, 95, 91, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8ccee000, live 9816088 B, free 65496 B, models 87 used / 87 total, model data 1292792 B`

### 1. Hatshepsut (`mips60-shared-brush-mappings`)

**16 MiB.** Replay `campaign-01-mips60-shared-brush-mappings-16`. 60 s completed.

- Loading peak `0x8ce15000` (-1,900 KiB) at vblank 26979. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce20000` (-1,856 KiB) at vblank 27440. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 5, 100, 83, 71, 96, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cbfa000, live 8834936 B, free 42104 B, models 87 used / 87 total, model data 1295678 B`

**32 MiB.** Replay `campaign-01-mips60-shared-brush-mappings-32`. 60 s completed.

- Loading peak `0x8ce15000` (-1,900 KiB) at vblank 26979. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce20000` (-1,856 KiB) at vblank 27440. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 5, 100, 83, 71, 96, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cbfa000, live 8834936 B, free 42104 B, models 87 used / 87 total, model data 1295678 B`

### 3. Tomb of Ramses (`mips60-shared-brush-mappings`)

**16 MiB.** Replay `campaign-03-mips60-shared-brush-mappings-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfd1000` (-124 KiB) at vblank 23891. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cee5000, live 11903912 B, free 32840 B, models 73 used / 73 total, model data 1094062 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1028 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfd1000, diff 135168`
- `SSDC: OUT OF MEMORY: new of 131 KB (134568 bytes) by 8c04b928`
  Allocation caller `CStaticArray<NetGraphEntry>::New(long)` (??:?).

**32 MiB.** Replay `campaign-03-mips60-shared-brush-mappings-32`. 60 s completed.

- Loading peak `0x8d0be000` (+824 KiB) at vblank 24119. GLdc opaque/punch-through/translucent capacity 142/8/160 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d124000` (+1,232 KiB) at vblank 25991. GLdc opaque/punch-through/translucent capacity 218/8/356 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 77, 98, 99, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cee5000, live 11903912 B, free 32840 B, models 73 used / 73 total, model data 1094062 B`

### 10. Metropolis (`mips60-shared-brush-mappings`)

**16 MiB.** Replay `campaign-10-mips60-shared-brush-mappings-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 31987. GLdc opaque/punch-through/translucent capacity 104/48/48 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ccc2000, live 9631128 B, free 65112 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 2988 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-10-mips60-shared-brush-mappings-32`. 60 s completed.

- Loading peak `0x8d062000` (+456 KiB) at vblank 32000. GLdc opaque/punch-through/translucent capacity 212/72/160 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d075000` (+532 KiB) at vblank 32940. GLdc opaque/punch-through/translucent capacity 220/72/188 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 92, 96, 91, 99, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ccc2000, live 9631128 B, free 65112 B, models 87 used / 87 total, model data 1292792 B`

### 11. Alley of the Sphinxes (`mips60-shared-brush-mappings`)

**16 MiB.** Replay `campaign-11-mips60-shared-brush-mappings-16`. 60 s completed.

- Loading peak `0x8cf8c000` (-400 KiB) at vblank 28504. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfb3000` (-244 KiB) at vblank 29574. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 80, 99, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cb38000, live 7982504 B, free 99912 B, models 87 used / 87 total, model data 1123439 B`

**32 MiB.** Replay `campaign-11-mips60-shared-brush-mappings-32`. 60 s completed.

- Loading peak `0x8cf8c000` (-400 KiB) at vblank 28504. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfb3000` (-244 KiB) at vblank 29574. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 80, 99, 100, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cb38000, live 7982504 B, free 99912 B, models 87 used / 87 total, model data 1123439 B`

### 2. Sand Canyon (`mips80-shared-brush-mappings`)

**16 MiB.** Replay `campaign-02-mips80-shared-brush-mappings-16`. 60 s completed.

- Loading peak `0x8cfb0000` (-256 KiB) at vblank 26145. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfc5000` (-172 KiB) at vblank 27881. GLdc opaque/punch-through/translucent capacity 452/8/180 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 88, 100, 97, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce76000, live 11394456 B, free 87640 B, models 110 used / 110 total, model data 1982038 B`

**32 MiB.** Replay `campaign-02-mips80-shared-brush-mappings-32`. 60 s completed.

- Loading peak `0x8cfb0000` (-256 KiB) at vblank 26145. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfc5000` (-172 KiB) at vblank 27881. GLdc opaque/punch-through/translucent capacity 452/8/180 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 88, 100, 97, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce76000, live 11394456 B, free 87640 B, models 110 used / 110 total, model data 1982038 B`

### 1. Hatshepsut (`mips60-shared-triangle-indices`)

**16 MiB.** Replay `campaign-01-mips60-shared-triangle-indices-16`. 60 s completed.

- Loading peak `0x8cdfd000` (-1,996 KiB) at vblank 26982. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce09000` (-1,948 KiB) at vblank 27441. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 5, 99, 83, 71, 95, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cbe4000, live 8745432 B, free 40824 B, models 87 used / 87 total, model data 1295678 B`

**32 MiB.** Replay `campaign-01-mips60-shared-triangle-indices-32`. 60 s completed.

- Loading peak `0x8cdfd000` (-1,996 KiB) at vblank 26982. GLdc opaque/punch-through/translucent capacity 240/8/200 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8ce09000` (-1,948 KiB) at vblank 27441. GLdc opaque/punch-through/translucent capacity 264/8/210 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 5, 99, 83, 71, 95, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cbe4000, live 8745432 B, free 40824 B, models 87 used / 87 total, model data 1295678 B`

### 3. Tomb of Ramses (`mips60-shared-triangle-indices`)

**16 MiB.** Replay `campaign-03-mips60-shared-triangle-indices-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 23965. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cec6000, live 11776416 B, free 32688 B, models 73 used / 73 total, model data 1094062 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1152 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 0 KB (96 bytes) by 8c05125e`
  Allocation caller `CModelData::Read_t(CTStream*)` (:?).

**32 MiB.** Replay `campaign-03-mips60-shared-triangle-indices-32`. 60 s completed.

- Loading peak `0x8d09f000` (+700 KiB) at vblank 24113. GLdc opaque/punch-through/translucent capacity 142/8/160 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d105000` (+1,108 KiB) at vblank 25985. GLdc opaque/punch-through/translucent capacity 218/8/356 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 78, 97, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cec6000, live 11776416 B, free 32688 B, models 73 used / 73 total, model data 1094062 B`

### 10. Metropolis (`mips60-shared-triangle-indices`)

**16 MiB.** Replay `campaign-10-mips60-shared-triangle-indices-16`. Failed 35.8 s into initial window.

- Loading peak `0x8cdf9000` (-2,012 KiB) at vblank 29784. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 31999. GLdc opaque/punch-through/translucent capacity 144/72/64 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 2, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8cca9000, live 9528080 B, free 65088 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3088 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfef000, diff 16384`
- `SSDC: OUT OF MEMORY: new of 15 KB (15360 bytes) by 8c058acc`
  Allocation caller `CProfileForm::StartTimer_internal(long)` (Engine/Base/Profiling.cpp:261).

**32 MiB.** Replay `campaign-10-mips60-shared-triangle-indices-32`. 60 s completed.

- Loading peak `0x8d049000` (+356 KiB) at vblank 32010. GLdc opaque/punch-through/translucent capacity 212/72/160 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d05c000` (+432 KiB) at vblank 32943. GLdc opaque/punch-through/translucent capacity 220/72/188 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 88, 100, 93, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cca9000, live 9528080 B, free 65088 B, models 87 used / 87 total, model data 1292792 B`

### 11. Alley of the Sphinxes (`mips60-shared-triangle-indices`)

**16 MiB.** Replay `campaign-11-mips60-shared-triangle-indices-16`. 60 s completed.

- Loading peak `0x8cf80000` (-448 KiB) at vblank 28510. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfa8000` (-288 KiB) at vblank 29580. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16, 71, 79, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb2c000, live 7933408 B, free 99184 B, models 87 used / 87 total, model data 1123439 B`

**32 MiB.** Replay `campaign-11-mips60-shared-triangle-indices-32`. 60 s completed.

- Loading peak `0x8cf80000` (-448 KiB) at vblank 28510. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfa8000` (-288 KiB) at vblank 29580. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16, 71, 79, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb2c000, live 7933408 B, free 99184 B, models 87 used / 87 total, model data 1123439 B`

### 2. Sand Canyon (`mips80-shared-triangle-indices`)

**16 MiB.** Replay `campaign-02-mips80-shared-triangle-indices-16`. 60 s completed.

- Loading peak `0x8cf9a000` (-344 KiB) at vblank 26154. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfaa000` (-280 KiB) at vblank 27891. GLdc opaque/punch-through/translucent capacity 472/8/160 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 87, 100, 97, 101, 99, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ce60000, live 11302152 B, free 89160 B, models 110 used / 110 total, model data 1982038 B`

**32 MiB.** Replay `campaign-02-mips80-shared-triangle-indices-32`. 60 s completed.

- Loading peak `0x8cf9a000` (-344 KiB) at vblank 26154. GLdc opaque/punch-through/translucent capacity 378/8/184 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cfaa000` (-280 KiB) at vblank 27891. GLdc opaque/punch-through/translucent capacity 472/8/160 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 87, 100, 97, 101, 99, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ce60000, live 11302152 B, free 89160 B, models 110 used / 110 total, model data 1982038 B`

### 3. Tomb of Ramses (`mips60-triangle-small-immediate`)

**16 MiB.** Replay `campaign-03-mips60-triangle-small-immediate-16`. Failed 0.9 s into initial window.

- Loading peak `0x8cfdc000` (-80 KiB) at vblank 23981. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 24092. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ce9a000, live 11596192 B, free 32688 B, models 73 used / 73 total, model data 1094062 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1328 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfef000, diff 16384`
- `SSDC: OUT OF MEMORY: new of 14 KB (14336 bytes) by 8c08007a`
  Allocation caller `CStaticArray<CLensFlareInfo>::New(long)` (Engine/Templates/StaticArray.cpp:48 (discriminator 7)).

**32 MiB.** Replay `campaign-03-mips60-triangle-small-immediate-32`. 60 s completed.

- Loading peak `0x8d073000` (+524 KiB) at vblank 24113. GLdc opaque/punch-through/translucent capacity 142/8/160 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d0d9000` (+932 KiB) at vblank 25985. GLdc opaque/punch-through/translucent capacity 218/8/356 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 78, 97, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce9a000, live 11596192 B, free 32688 B, models 73 used / 73 total, model data 1094062 B`

### 10. Metropolis (`mips60-triangle-small-immediate`)

**16 MiB.** Replay `campaign-10-mips60-triangle-small-immediate-16`. Failed 35.8 s into initial window.

- Loading peak `0x8cdcd000` (-2,188 KiB) at vblank 29784. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfe7000` (-36 KiB) at vblank 31999. GLdc opaque/punch-through/translucent capacity 144/72/64 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 2, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8cc7d000, live 9347856 B, free 65088 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3264 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff6000, was 0x8cfe7000, diff 61440`
- `GLdc: cannot allocate 61472 B for a polygon block`

**32 MiB.** Replay `campaign-10-mips60-triangle-small-immediate-32`. 60 s completed.

- Loading peak `0x8d01d000` (+180 KiB) at vblank 32010. GLdc opaque/punch-through/translucent capacity 212/72/160 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d030000` (+256 KiB) at vblank 32943. GLdc opaque/punch-through/translucent capacity 220/72/188 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 88, 100, 93, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc7d000, live 9347856 B, free 65088 B, models 87 used / 87 total, model data 1292792 B`

### 11. Alley of the Sphinxes (`mips60-triangle-small-immediate`)

**16 MiB.** Replay `campaign-11-mips60-triangle-small-immediate-16`. 60 s completed.

- Loading peak `0x8cf54000` (-624 KiB) at vblank 28510. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf7c000` (-464 KiB) at vblank 29580. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16, 71, 79, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb00000, live 7753184 B, free 99184 B, models 87 used / 87 total, model data 1123439 B`

**32 MiB.** Replay `campaign-11-mips60-triangle-small-immediate-32`. 60 s completed.

- Loading peak `0x8cf54000` (-624 KiB) at vblank 28510. GLdc opaque/punch-through/translucent capacity 268/48/264 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf7c000` (-464 KiB) at vblank 29580. GLdc opaque/punch-through/translucent capacity 268/56/292 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 16, 71, 79, 100, 99, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cb00000, live 7753184 B, free 99184 B, models 87 used / 87 total, model data 1123439 B`

### 3. Tomb of Ramses (`mips60-gl-chunk-pack`)

**16 MiB.** Replay `campaign-03-mips60-gl-chunk-pack-16`. Failed 0.9 s into initial window.

- Loading peak `0x8cfdc000` (-80 KiB) at vblank 23984. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 24095. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ce9a000, live 11596208 B, free 32672 B, models 73 used / 73 total, model data 1094062 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1328 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfef000, diff 16384`
- `SSDC: OUT OF MEMORY: new of 14 KB (14336 bytes) by 8c08007a`
  Allocation caller `CRenderer::AddLensFlare(CEntity*, CLightSource*, CProjection3D*, long)` (:?).

**32 MiB.** Replay `campaign-03-mips60-gl-chunk-pack-32`. 60 s completed.

- Loading peak `0x8d06e000` (+504 KiB) at vblank 24116. GLdc opaque/punch-through/translucent capacity 128/8/152 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8d0bd000` (+820 KiB) at vblank 24624. GLdc opaque/punch-through/translucent capacity 200/8/264 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 78, 98, 100, 100, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce9a000, live 11596208 B, free 32672 B, models 73 used / 73 total, model data 1094062 B`

### 10. Metropolis (`mips60-gl-chunk-pack`)

**16 MiB.** Replay `campaign-10-mips60-gl-chunk-pack-16`. Failed 35.8 s into initial window.

- Loading peak `0x8cdcd000` (-2,188 KiB) at vblank 29777. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 31992. GLdc opaque/punch-through/translucent capacity 192/72/72 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 1, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8cc7d000, live 9347760 B, free 65184 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3264 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfed000, diff 12288`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`
- `(/cd/SE1_10b.gro/Textures/Interface/Crosshairs/Crosshair1.tex) Cannot init inflation - ZLIB error: Z_MEM_ERROR     - (null)`

**32 MiB.** Replay `campaign-10-mips60-gl-chunk-pack-32`. 60 s completed.

- Loading peak `0x8d010000` (+128 KiB) at vblank 32190. GLdc opaque/punch-through/translucent capacity 192/72/152 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d025000` (+212 KiB) at vblank 32956. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 83, 100, 93, 101, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc7d000, live 9347760 B, free 65184 B, models 87 used / 87 total, model data 1292792 B`

### 11. Alley of the Sphinxes (`mips60-gl-chunk-pack`)

**16 MiB.** Replay `campaign-11-mips60-gl-chunk-pack-16`. 60 s completed.

- Loading peak `0x8cf4b000` (-660 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 248/40/248 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf73000` (-500 KiB) at vblank 31012. GLdc opaque/punch-through/translucent capacity 304/48/208 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 79, 100, 83, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cb00000, live 7753184 B, free 99184 B, models 87 used / 87 total, model data 1123439 B`

**32 MiB.** Replay `campaign-11-mips60-gl-chunk-pack-32`. 60 s completed.

- Loading peak `0x8cf4b000` (-660 KiB) at vblank 28505. GLdc opaque/punch-through/translucent capacity 248/40/248 KiB. Draw scratch 80 KiB.
- Gameplay peak `0x8cf73000` (-500 KiB) at vblank 31012. GLdc opaque/punch-through/translucent capacity 304/48/208 KiB. Draw scratch 80 KiB.
- Logged simulation speed samples during gameplay 17, 71, 79, 100, 83, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cb00000, live 7753184 B, free 99184 B, models 87 used / 87 total, model data 1123439 B`

### 3. Tomb of Ramses (`mips60-gl-batched-scratch`)

**16 MiB.** Replay `campaign-03-mips60-gl-batched-scratch-16`. Failed 0.9 s into initial window.

- Loading peak `0x8cfdd000` (-76 KiB) at vblank 23987. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 24089. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ce9a000, live 11596008 B, free 31208 B, models 73 used / 73 total, model data 1094062 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1328 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`

**32 MiB.** Replay `campaign-03-mips60-gl-batched-scratch-32`. 60 s completed.

- Loading peak `0x8d062000` (+456 KiB) at vblank 24110. GLdc opaque/punch-through/translucent capacity 128/8/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8d0b4000` (+784 KiB) at vblank 24664. GLdc opaque/punch-through/translucent capacity 200/8/264 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 79, 97, 99, 100, 99, 101%.
- `SSDC: world model memory: after entity precache, heap break 8ce9a000, live 11596008 B, free 31208 B, models 73 used / 73 total, model data 1094062 B`

### 10. Metropolis (`mips60-gl-batched-scratch`)

**16 MiB.** Replay `campaign-10-mips60-gl-batched-scratch-16`. Failed 35.9 s into initial window.

- Loading peak `0x8cdce000` (-2,184 KiB) at vblank 29771. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 31991. GLdc opaque/punch-through/translucent capacity 192/72/152 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 0, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8cc7e000, live 9348376 B, free 67000 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3272 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff6000, was 0x8cfee000, diff 32768`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `Cannot load message'Data/Messages/Background/MetropolisStart.txt': (/cd/1_00c.gro/Data/Messages/Background/MetropolisStart.txt) Cannot init inflation - ZLIB error: Z_MEM_ERROR     - (null)`

**32 MiB.** Replay `campaign-10-mips60-gl-batched-scratch-32`. 60 s completed.

- Loading peak `0x8cff9000` (+36 KiB) at vblank 32186. GLdc opaque/punch-through/translucent capacity 192/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8d00b000` (+108 KiB) at vblank 32951. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 17, 82, 100, 97, 94, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cc7e000, live 9348376 B, free 67000 B, models 87 used / 87 total, model data 1292792 B`

### 1. Hatshepsut (`mips120-gl-batched-scratch`)

**16 MiB.** Replay `campaign-01-mips120-gl-batched-scratch-16`. 60 s completed.

- Loading peak `0x8cf16000` (-872 KiB) at vblank 29873. GLdc opaque/punch-through/translucent capacity 224/8/192 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cf1e000` (-840 KiB) at vblank 32323. GLdc opaque/punch-through/translucent capacity 224/8/200 KiB. Draw scratch 48 KiB.
- Logged simulation speed samples during gameplay 53, 99, 99, 102, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cd9f000, live 10490264 B, free 108856 B, models 121 used / 121 total, model data 2599256 B`

**32 MiB.** Replay `campaign-01-mips120-gl-batched-scratch-32`. 60 s completed.

- Loading peak `0x8cf16000` (-872 KiB) at vblank 29873. GLdc opaque/punch-through/translucent capacity 224/8/192 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cf1e000` (-840 KiB) at vblank 32323. GLdc opaque/punch-through/translucent capacity 224/8/200 KiB. Draw scratch 48 KiB.
- Logged simulation speed samples during gameplay 53, 99, 99, 102, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cd9f000, live 10490264 B, free 108856 B, models 121 used / 121 total, model data 2599256 B`

### 10. Metropolis (`mips60-gl-chunk-pack-stored-crosshair`)

**16 MiB.** Replay `campaign-10-mips60-gl-chunk-pack-stored-crosshair-16`. Failed 35.9 s into initial window.

- Loading peak `0x8cdcd000` (-2,188 KiB) at vblank 29784. GLdc opaque/punch-through/translucent capacity 32/8/32 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 32001. GLdc opaque/punch-through/translucent capacity 192/72/72 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 2, 0, 0%.
- `SSDC: world model memory: after entity precache, heap break 8cc7d000, live 9347912 B, free 65032 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3280 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-10-mips60-gl-chunk-pack-stored-crosshair-32`. 60 s completed.

- Loading peak `0x8d011000` (+132 KiB) at vblank 32199. GLdc opaque/punch-through/translucent capacity 192/72/152 KiB. Draw scratch 128 KiB.
- Gameplay peak `0x8d025000` (+212 KiB) at vblank 32973. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 128 KiB.
- Logged simulation speed samples during gameplay 17, 81, 99, 93, 98, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cc7d000, live 9347912 B, free 65032 B, models 87 used / 87 total, model data 1292792 B`

### 10. Metropolis (`mips60-gl-batched-scratch-stored-ui`)

**16 MiB.** Replay `campaign-10-mips60-gl-batched-scratch-stored-ui-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfee000` (-8 KiB) at vblank 32037. GLdc opaque/punch-through/translucent capacity 192/72/144 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8cc7e000, live 9348712 B, free 66664 B, models 87 used / 87 total, model data 1292792 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3260 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfee000, diff 8192`
- `GLdc: cannot allocate 8224 B for a polygon block`

**32 MiB.** Replay `campaign-10-mips60-gl-batched-scratch-stored-ui-32`. 60 s completed.

- Loading peak `0x8cff8000` (+32 KiB) at vblank 32231. GLdc opaque/punch-through/translucent capacity 192/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8d00d000` (+116 KiB) at vblank 32902. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 18, 91, 100, 91, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8cc7e000, live 9348712 B, free 66664 B, models 87 used / 87 total, model data 1292792 B`

### 10. Metropolis (`mips40-gl-batched-scratch-stored-ui`)

**16 MiB.** Replay `campaign-10-mips40-gl-batched-scratch-stored-ui-16`. Failed 9.0 s into initial window.

- Loading peak `0x8cfe7000` (-36 KiB) at vblank 32231. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 32769. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 19%.
- `SSDC: world model memory: after entity precache, heap break 8cc70000, live 9293632 B, free 64400 B, models 87 used / 87 total, model data 1261000 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3316 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff6000, was 0x8cfef000, diff 28672`
- `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c9456`
  Allocation caller `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (Engine/Base/Stream.cpp:1037).

**32 MiB.** Replay `campaign-10-mips40-gl-batched-scratch-stored-ui-32`. 60 s completed.

- Loading peak `0x8cfe7000` (-36 KiB) at vblank 32231. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cffd000` (+52 KiB) at vblank 32898. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 19, 89, 100, 98, 94, 99%.
- `SSDC: world model memory: after entity precache, heap break 8cc70000, live 9293632 B, free 64400 B, models 87 used / 87 total, model data 1261000 B`

### 10. Metropolis (`mips40-gl-batched-scratch-stored-projectile`)

**16 MiB.** Replay `campaign-10-mips40-gl-batched-scratch-stored-projectile-16`. Failed 12.2 s into initial window.

- Loading peak `0x8cfe7000` (-36 KiB) at vblank 32216. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfee000` (-8 KiB) at vblank 32794. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 17%.
- `SSDC: world model memory: after entity precache, heap break 8cc70000, live 9293360 B, free 64672 B, models 87 used / 87 total, model data 1261000 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3316 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff4000, was 0x8cfee000, diff 24576`

**32 MiB.** Replay `campaign-10-mips40-gl-batched-scratch-stored-projectile-32`. 60 s completed.

- Loading peak `0x8cfe7000` (-36 KiB) at vblank 32216. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cff4000` (+16 KiB) at vblank 33170. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 17, 70, 101, 100, 93, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cc70000, live 9293360 B, free 64672 B, models 87 used / 87 total, model data 1261000 B`

### 3. Tomb of Ramses (`mips30-gl-batched-scratch-stored-projectile`)

**16 MiB.** Replay `campaign-03-mips30-gl-batched-scratch-stored-projectile-16`. World loaded, failure before gameplay.

- Loading peak `0x8cfef000` (-4 KiB) at vblank 24122. GLdc opaque/punch-through/translucent capacity 32/8/40 KiB. Draw scratch 32 KiB.
- `SSDC: world model memory: after entity precache, heap break 8ce89000, live 11527056 B, free 30528 B, models 73 used / 73 total, model data 1052490 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 1396 KB left of 16 MB; video RAM for textures: 3106 KB used, 1852 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 2 KB (2048 bytes) by 8c0807aa`
  Allocation caller `CRenderer::RenderOneModel(CEntity&, CModelObject&, CPlacement3D const&, float, long, unsigned long)` (:?).

**32 MiB.** Replay `campaign-03-mips30-gl-batched-scratch-stored-projectile-32`. 60 s completed.

- Loading peak `0x8d050000` (+384 KiB) at vblank 24137. GLdc opaque/punch-through/translucent capacity 128/8/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8d098000` (+672 KiB) at vblank 24680. GLdc opaque/punch-through/translucent capacity 200/8/264 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 75, 98, 101, 99, 100, 100%.
- `SSDC: world model memory: after entity precache, heap break 8ce89000, live 11527056 B, free 30528 B, models 73 used / 73 total, model data 1052490 B`

### 10. Metropolis (`mips30-gl-batched-scratch-stored-projectile`)

**16 MiB.** Replay `campaign-10-mips30-gl-batched-scratch-stored-projectile-16`. 60 s completed.

- Loading peak `0x8cfe4000` (-48 KiB) at vblank 32030. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfec000` (-16 KiB) at vblank 33840. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 17, 79, 97, 96, 95, 101%.
- Sampled player movement from `(-42.00000 -7.99875 34.00000)` to `(-36.42965 -7.99603 20.74729)` over render frames 553 to 1048.
- `SSDC: world model memory: after entity precache, heap break 8cc68000, live 9258472 B, free 66792 B, models 87 used / 87 total, model data 1240808 B`

**32 MiB.** Replay `campaign-10-mips30-gl-batched-scratch-stored-projectile-32`. 60 s completed.

- Loading peak `0x8cfe4000` (-48 KiB) at vblank 32030. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfec000` (-16 KiB) at vblank 33840. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 17, 79, 97, 96, 95, 101%.
- `SSDC: world model memory: after entity precache, heap break 8cc68000, live 9258472 B, free 66792 B, models 87 used / 87 total, model data 1240808 B`

### 10. Metropolis (`mips40-gl-batched-scratch-stack40`)

**16 MiB.** Replay `campaign-10-mips40-gl-batched-scratch-stack40-16`. Failed 12.2 s into initial window.

- Loading peak `0x8cfe1000` (-60 KiB) at vblank 32215. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfef000` (-4 KiB) at vblank 33063. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 24%.
- Sampled game stack high water 19,280 B of 40,960 B.
- `SSDC: world model memory: after entity precache, heap break 8cc6a000, live 9268616 B, free 64840 B, models 87 used / 87 total, model data 1261000 B`
- `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3340 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
- `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
- `SSDC: OUT OF MEMORY: new of 4 KB (4096 bytes) by 8c1c9456`
  Allocation caller `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]` (??:?).

**32 MiB.** Replay `campaign-10-mips40-gl-batched-scratch-stack40-32`. 60 s completed.

- Loading peak `0x8cfe1000` (-60 KiB) at vblank 32215. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cff0000` (+0 KiB) at vblank 33063. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 24, 80, 96, 99, 94, 100%.
- Sampled game stack high water 19,280 B of 40,960 B.
- `SSDC: world model memory: after entity precache, heap break 8cc6a000, live 9268616 B, free 64840 B, models 87 used / 87 total, model data 1261000 B`

### 10. Metropolis (`mips30-gl-batched-scratch-stack40`)

**16 MiB.** Replay `campaign-10-mips30-gl-batched-scratch-stack40-16`. 60 s completed.

- Loading peak `0x8cfd8000` (-96 KiB) at vblank 32215. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfe6000` (-40 KiB) at vblank 33063. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 24, 80, 96, 99, 94, 100%.
- Sampled game stack high water 19,280 B of 40,960 B.
- Sampled player movement from `(-42.00000 -7.99875 34.00000)` to `(-10.11718 -7.99478 19.43392)` over render frames 567 to 1123.
- `SSDC: world model memory: after entity precache, heap break 8cc62000, live 9233824 B, free 66864 B, models 87 used / 87 total, model data 1240808 B`

**32 MiB.** Replay `campaign-10-mips30-gl-batched-scratch-stack40-32`. 60 s completed.

- Loading peak `0x8cfd8000` (-96 KiB) at vblank 32215. GLdc opaque/punch-through/translucent capacity 184/72/152 KiB. Draw scratch 32 KiB.
- Gameplay peak `0x8cfe6000` (-40 KiB) at vblank 33063. GLdc opaque/punch-through/translucent capacity 192/72/168 KiB. Draw scratch 32 KiB.
- Logged simulation speed samples during gameplay 24, 80, 96, 99, 94, 100%.
- Sampled game stack high water 19,280 B of 40,960 B.
- `SSDC: world model memory: after entity precache, heap break 8cc62000, live 9233824 B, free 66864 B, models 87 used / 87 total, model data 1240808 B`

## Valley of the Kings allocation trace

The diagnostic build adds a 128 KiB event ring. The recorded
loading and gameplay peaks are from the diagnostic run, and the
values below count requested payload bytes. Repeated requests
at a shared program address are grouped together.

Replay `campaign-04-mips120-trace-32`. Lost records / unmatched frees / duplicate live addresses 0/0/0.

### Loading trace peak +7,364 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 3,358,236 B |
| `LTO-folded four-byte CStaticArray elements` | 1,517,832 B |
| `LTO-folded eight-byte CStaticArray elements` | 1,433,712 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 974,512 B |
| `CStaticArray<BSPNode<double, 3> >::New(long)` | 733,392 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CStaticArray<BSPNode<double, 3> >::New(long)` | 417,168 B |
| `CTextureData::Read_t(CTStream*)` | 349,524 B |
| `CStaticArray<CBrushPolygon>::New(long)` | 340,484 B |
| `CWorld::AddEntityToCollisionGrid(CEntity*, AABBox<float, 3> const&)` | 221,184 B |
| `LTO-folded four-byte CStaticArray elements` | 209,440 B |

### Gameplay trace peak +7,596 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 3,358,236 B |
| `LTO-folded four-byte CStaticArray elements` | 1,517,832 B |
| `LTO-folded eight-byte CStaticArray elements` | 1,433,712 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 974,512 B |
| `allocate_block` | 831,520 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CStaticArray<BSPNode<double, 3> >::New(long)` | 417,168 B |
| `CTextureData::Read_t(CTStream*)` | 349,524 B |
| `CStaticArray<CBrushPolygon>::New(long)` | 340,484 B |
| `CWorld::AddEntityToCollisionGrid(CEntity*, AABBox<float, 3> const&)` | 221,184 B |
| `LTO-folded four-byte CStaticArray elements` | 209,440 B |

## Karnak allocation trace

The diagnostic build adds a 128 KiB event ring. The recorded
loading and gameplay peaks are from the diagnostic run, and the
values below count requested payload bytes. Repeated requests
at a shared program address are grouped together.

Replay `campaign-12-trace-distinct-32`. Lost records / unmatched frees / duplicate live addresses 0/0/0.

### Loading trace peak +11,676 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 3,240,792 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 1,583,848 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 977,069 B |
| `ModelTextureVertex::ModelTextureVertex()` | 880,628 B |
| `ModelMipInfo::Read_t(CTStream*, long, long, long)` | 814,848 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CTextureData::Read_t(CTStream*)` | 349,524 B |
| `CModelData::Read_t(CTStream*)` | 198,144 B |
| `AV_MEMCPY4` | 196,608 B |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |

### Gameplay trace peak +11,988 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 3,240,792 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 1,583,848 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 977,069 B |
| `ModelTextureVertex::ModelTextureVertex()` | 880,628 B |
| `ModelMipInfo::Read_t(CTStream*, long, long, long)` | 814,848 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CTextureData::Read_t(CTStream*)` | 349,524 B |
| `CModelData::Read_t(CTStream*)` | 198,144 B |
| `AV_MEMCPY4` | 196,608 B |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |

The Karnak diagnostic disables GCC identical-code folding at compile and
link time so that template allocation callers remain distinguishable.
Its loaded image is 176,476 bytes larger than the untraced baseline.
The stock diagnostic stopped during model loading on a 22,544-byte
allocation in `ModelMipInfo::Read_t` (`campaign-12-trace-distinct-16`).

The next two traces use the combined 60-polygon profile with
deferred precache and the original projectile texture.

## Tomb of Ramses allocation trace

The diagnostic build adds a 128 KiB event ring. The recorded
loading and gameplay peaks are from the diagnostic run, and the
values below count requested payload bytes. Repeated requests
at a shared program address are grouped together.

Replay `campaign-03-mips60-residency-trace-32`. Lost records / unmatched frees / duplicate live addresses 0/0/0.

### Loading trace peak +1,652 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 2,170,080 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 1,485,736 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 822,920 B |
| `CLight::CLight()` | 662,760 B |
| `CBrushVertex::CBrushVertex()` | 440,340 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `AV_MEMCPY4` | 196,608 B |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |
| `named_array_init` | 104,448 B |
| `InitStreams()` | 92,164 B |

### Gameplay trace peak +2,080 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 2,170,080 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 1,485,736 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 822,920 B |
| `CLight::CLight()` | 662,760 B |
| `allocate_block` | 472,256 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `AV_MEMCPY4` | 196,608 B |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |
| `named_array_init` | 104,448 B |
| `InitStreams()` | 92,164 B |

## Metropolis allocation trace

The diagnostic build adds a 128 KiB event ring. The recorded
loading and gameplay peaks are from the diagnostic run, and the
values below count requested payload bytes. Repeated requests
at a shared program address are grouped together.

Replay `campaign-10-mips60-residency-trace-32`. Lost records / unmatched frees / duplicate live addresses 0/0/0.

### Loading trace peak +876 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 1,868,420 B |
| `CModelData::Read_t(CTStream*)` | 688,416 B |
| `ModelTextureVertex::ModelTextureVertex()` | 666,764 B |
| `CStaticArray<ModelPolygon>::New(long)` | 606,892 B |
| `CStaticArray<long>::New(long)` | 482,308 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CModelData::Read_t(CTStream*)` | 198,144 B |
| `AV_MEMCPY4` | 196,608 B |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |
| `AV_MEMCPY4` | 131,072 B |

### Gameplay trace peak +1,236 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 1,868,420 B |
| `CModelData::Read_t(CTStream*)` | 688,416 B |
| `ModelTextureVertex::ModelTextureVertex()` | 666,876 B |
| `CStaticArray<ModelPolygon>::New(long)` | 606,924 B |
| `CStaticArray<long>::New(long)` | 483,352 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CModelData::Read_t(CTStream*)` | 198,144 B |
| `AV_MEMCPY4` | 196,608 B |
| `CTextureData::Read_t(CTStream*)` | 196,596 B |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |

Between the early cold-loading marker and the settled gameplay
marker, the Metropolis trace grew by 2,317,363 requested live
bytes. Its largest contributions included 382,176 B of GLdc
list blocks, 281,204 B of model texture vertices, 275,424 B at
a model-data allocation site and 244,016 B of model polygons.

The later stock Tomb run with shared brush mappings reached
the first world frames before requesting 134,568 B at the
16-bit model frame allocator. The asset audit identifies the
matching array in `Models/Weapons/SingleShotgun/SingleShotgun.mdl`,
189 vertices by 89 frames at 8 bytes per vertex. The current
Dreamcast model loader retains the first-person weapon precision.

## Tomb after the GLdc scratch changes allocation trace

The diagnostic build adds a 128 KiB event ring. The recorded
loading and gameplay peaks are from the diagnostic run, and the
values below count requested payload bytes. Repeated requests
at a shared program address are grouped together.

Replay `campaign-03-mips30-gl-allocation-trace-32`. Lost records / unmatched frees / duplicate live addresses 0/0/0.

### Loading trace peak +556 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 1,879,740 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 1,167,364 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 822,920 B |
| `CLight::CLight()` | 662,760 B |
| `CBrushVertex::CBrushVertex()` | 440,340 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |
| `named_array_init` | 104,448 B |
| `InitStreams()` | 92,164 B |
| `CStaticArray<ModelFrameVertex8>::New(long)` | 91,760 B |

### Gameplay trace peak +848 KiB

| Allocation site | Total live at peak |
| --- | ---: |
| `CStaticArray<CBrushPolygon>::New(long)` | 1,879,740 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 1,167,364 B |
| `CBrushShadowMap::ReadLayers_t(CTStream*)` | 822,920 B |
| `CLight::CLight()` | 662,760 B |
| `CBrushVertex::CBrushVertex()` | 440,340 B |

| Allocation site | Individual allocation |
| --- | ---: |
| `CModelData::Read_t(CTStream*)` | 139,104 B |
| `CModelData::Read_t(CTStream*)` | 134,568 B |
| `named_array_init` | 104,448 B |
| `InitStreams()` | 92,164 B |
| `CStaticArray<ModelFrameVertex8>::New(long)` | 91,760 B |

The trace uses the 30-polygon profile, stored assets and the
64 KiB game stack. The event ring and the build with GCC
identical-code folding disabled add 175,828 B to the loaded
image compared with the non-traced build.

## Alley of the Sphinxes transient allocation

The 32 MiB diagnostic `campaign-11-mips60-alley-trace-32` used
the combined 60-polygon profile with deferred precache. Its
trace ring and unfused compiler build add 175,904 B to the
loaded image. The same post-dialog movement triggers a 192 KiB
heap extension as in the normal replay.

| Vblank | Event | Requested bytes |
| --- | --- | ---: |
| 29604 | `CTextureData::Read_t` reads packed version 3 frames | 98,298 |
| 29612 | `Convert` allocates expanded RGBA frames in `Texture.cpp` | 196,596 |
| 29613 | Packed frames are freed | 98,298 |
| 29638 | Expanded frames are freed | 196,596 |

Both frame arrays are live at the extension. The requested
payload of the two arrays totals 294,894 B.

## Longer Hatshepsut replay

The smaller 120-polygon profile uses a three-minute attempt with
extended controller inputs. All timings are emulated vblanks.

- 16 MiB `hatshepsut-lean-180s-16`. 180 s completed. Loading / gameplay peaks -208 KiB / -172 KiB.
  Sampled player position from `(0.00000 18.26673 -143.50000)` at render frame 742 to `(-6.99845 26.61144 -199.30655)` at render frame 7691.
- 32 MiB `hatshepsut-lean-180s-32`. 180 s completed. Loading / gameplay peaks -208 KiB / -172 KiB.
  Sampled player position from `(0.00000 18.26673 -143.50000)` at render frame 743 to `(-6.99845 26.61144 -199.30655)` at render frame 7678.

## Metropolis stationary comparison

The 32 MiB follow-up leaves the player stationary after
NETRICSA to keep the view comparable. Both capture a full
minute after opening cameras and deferred loads.

| Build | Gameplay peak vs stock | Rendered frames |
| --- | ---: | ---: |
| control | +800 KiB | 418 |
| packed | +708 KiB | 417 |

The final status lines reported 481 draw calls and 8,867 vertices
per frame in both recordings. The 30-second pilot ended during
the initial cold load and is excluded from this comparison.

## Metropolis stationary draw scratch comparison

32 MiB, using the same 60-polygon profile and archives.

| Build | Gameplay peak vs stock | Draw scratch | Rendered frames |
| --- | ---: | ---: | ---: |
| Packed lists | +212 KiB | 128 KiB | 400 |
| Bounded scratch | +108 KiB | 32 KiB | 400 |

The final sample reports 481 draw calls, 8,867 vertices and
132.7 ms per frame in each build.

## Three-minute Hatshepsut replay with standard precache

This build uses packed shadow rectangles, shared mappings and
shared triangle indices, with the 120-polygon cap and original
archive compression. Standard entity precache remains enabled.
The pilot with a menu-opening input is excluded. This replay
validates the game remains unpaused throughout the full window.

- 16 MiB `campaign-01-mips120-shared-triangle-indices-soak-16`. 180 s completed. Loading / gameplay peaks -776 KiB / -740 KiB.
  Simulation speed samples 53, 100, 99, 101, 100, 99, 99, 99, 99, 90, 88, 79, 81, 79, 80, 80, 78, 80%.
- 32 MiB `campaign-01-mips120-shared-triangle-indices-soak-32`. 180 s completed. Loading / gameplay peaks -776 KiB / -740 KiB.
  Simulation speed samples 53, 100, 99, 101, 100, 99, 99, 99, 99, 90, 88, 79, 81, 79, 80, 80, 78, 80%.

## Longer Metropolis replays

The 30-polygon profiles use the same stored assets. The
extended movement route tests three minutes after the
opening camera and NETRICSA.

- 16 MiB, 64 KiB stack, `campaign-10-mips30-gl-batched-scratch-stored-projectile-soak-16`. Failed 13.4 s into gameplay. Loading / gameplay peaks -48 KiB / -4 KiB.
  Game thread stack high water 19,280 B of 65,536 B.
  Simulation speed samples 17, 79%.
  `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3356 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
  `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfef000, diff 16384`
  `SSDC: OUT OF MEMORY: new of 18 KB (19008 bytes) by 8c03bb76`
- 32 MiB, 64 KiB stack, `campaign-10-mips30-gl-batched-scratch-stored-projectile-soak-32`. 180 s completed. Loading / gameplay peaks -48 KiB / +36 KiB.
  Game thread stack high water 19,280 B of 65,536 B.
  Simulation speed samples 17, 79, 96, 99, 96, 100, 100, 101, 101, 101, 101, 100, 101, 100, 101, 101, 101, 101%.
- 16 MiB, 40 KiB stack, `campaign-10-mips30-gl-batched-scratch-stack40-soak-16`. 180 s completed. Loading / gameplay peaks -96 KiB / -40 KiB.
  Game thread stack high water 19,280 B of 40,960 B.
  Simulation speed samples 24, 80, 96, 99, 94, 100, 100, 101, 101, 100, 101, 101, 101, 100, 100, 100, 100, 101%.
- 32 MiB, 40 KiB stack, `campaign-10-mips30-gl-batched-scratch-stack40-soak-32`. 180 s completed. Loading / gameplay peaks -96 KiB / -40 KiB.
  Game thread stack high water 19,280 B of 40,960 B.
  Simulation speed samples 24, 80, 96, 99, 94, 100, 100, 101, 101, 100, 101, 101, 101, 100, 100, 100, 100, 101%.
- 16 MiB, 40 KiB stack and immediate allocation on demand, `campaign-10-mips30-gl-lazy-immediate-soak-16`. Failed 13.6 s into gameplay. Loading / gameplay peaks -72 KiB / -4 KiB.
  Game thread stack high water 19,280 B of 40,960 B.
  Simulation speed samples 17, 79%.
  `Last stage: SSDC: loading 'starting session' 100%  (RAM: 3396 KB left of 16 MB; video RAM for textures: 3482 KB used, 1476 KB left)`
  `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`
  `SSDC: OUT OF MEMORY: new of 3 KB (4032 bytes) by 8c04d4fc`
- 32 MiB, 40 KiB stack and immediate allocation on demand, `campaign-10-mips30-gl-lazy-immediate-soak-32`. 180 s completed. Loading / gameplay peaks -72 KiB / +12 KiB.
  Game thread stack high water 19,280 B of 40,960 B.
  Simulation speed samples 17, 79, 96, 99, 96, 100, 100, 101, 101, 101, 101, 100, 101, 100, 101, 101, 101, 101%.

## Tomb of Ramses polygon and shadow residency

All variants use the same 30-polygon profile, deferred precache,
stored archive entries, 64 KiB game stack and one-minute
movement script. Each row adds only the named change. Heap peaks
are relative to the stock KOS ceiling. The loading window includes
the opening camera and NETRICSA. Live heap is sampled after world
setup at the existing after-entity-precache marker.

| Variant | RAM | Result | Live heap after setup | Saved vs prior | Loading peak | Gameplay peak |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| Control | 16 MiB | World loaded, failure before gameplay | 11,527,056 B | — | -4 KiB | — |
| Control | 32 MiB | 60 s completed | 11,527,056 B | — | +384 KiB | +672 KiB |
| Shared shadow mappings | 16 MiB | World loaded, failure before gameplay | 11,430,032 B | +97,024 B | -4 KiB | — |
| Shared shadow mappings | 32 MiB | 60 s completed | 11,430,032 B | +97,024 B | +288 KiB | +576 KiB |
| Plus inline shadow masks | 16 MiB | World loaded, failure before gameplay | 11,385,216 B | +44,816 B | -4 KiB | — |
| Plus inline shadow masks | 32 MiB | 60 s completed | 11,385,216 B | +44,816 B | +248 KiB | +540 KiB |
| Plus lossless shadow mask compression | 16 MiB | Failed 3.0 s into gameplay | 11,055,008 B | +330,208 B | -76 KiB | -20 KiB |
| Plus lossless shadow mask compression | 32 MiB | 60 s completed | 11,055,008 B | +330,208 B | -76 KiB | +220 KiB |

GLdc capacity at each heap peak is opaque / punch-through /
translucent in KiB.

| Replay | Loading GLdc capacity | Gameplay GLdc capacity |
| --- | ---: | ---: |
| `campaign-03-mips30-gl-batched-scratch-stored-projectile-16` | 32/8/40 | — |
| `campaign-03-mips30-gl-batched-scratch-stored-projectile-32` | 128/8/152 | 200/8/264 |
| `campaign-03-mips30-shadow-mappings-16` | 40/8/64 | — |
| `campaign-03-mips30-shadow-mappings-32` | 128/8/152 | 200/8/264 |
| `campaign-03-mips30-inline-shadow-masks-16` | 48/8/88 | — |
| `campaign-03-mips30-inline-shadow-masks-32` | 128/8/152 | 200/8/264 |
| `campaign-03-mips30-compressed-shadow-masks-16` | 128/8/152 | 128/8/176 |
| `campaign-03-mips30-compressed-shadow-masks-32` | 128/8/152 | 200/8/264 |

The desktop test exercised 10,000 mapping round trips,
failed stream reads and raw, inline and compressed masks.
On the SH-4, the mapping slot changes from 24 to 4 bytes.
Every tested mask reproduced its original bytes, including all
15,693 masks from Tomb of Ramses. Its 2,794 inline masks avoid
an estimated 44,704 bytes in KOS allocation chunks. The remaining
compression choices save an estimated 329,920 bytes in those
chunks. These payload-based estimates exclude whole-heap effects.
The combined SH-4 ELF adds 1,856 bytes to the loaded image
according to the two loadable segment sizes.

- `campaign-03-mips30-gl-batched-scratch-stored-projectile-16`. `Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096`. `SSDC: OUT OF MEMORY: new of 2 KB (2048 bytes) by 8c0807aa`.
  Caller `8c0807aa` is `CRenderer::RenderOneModel(CEntity&, CModelObject&, CPlacement3D const&, float, long, unsigned long)`.
- `campaign-03-mips30-gl-batched-scratch-stored-projectile-32` simulation speed samples 75, 98, 101, 99, 100, 100%.
- `campaign-03-mips30-shadow-mappings-16`. `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`. `GLdc: cannot allocate 8224 B for a polygon block`.
- `campaign-03-mips30-shadow-mappings-32` simulation speed samples 74, 98, 101, 100, 100, 100%.
- `campaign-03-mips30-inline-shadow-masks-16`. `Out of memory. Requested sbrk_base 0x8cff2000, was 0x8cfef000, diff 12288`. `SSDC: OUT OF MEMORY: new of 10 KB (10240 bytes) by 8c14d424`.
  Caller `8c14d424` is `CPlayerWeapons::RenderWeaponModel(CPerspectiveProjection3D&, CDrawPort*, Vector<float, 3>, unsigned long, unsigned long, long)`.
- `campaign-03-mips30-inline-shadow-masks-32` simulation speed samples 75, 98, 100, 100, 100, 100%.
- `campaign-03-mips30-compressed-shadow-masks-16`. `Out of memory. Requested sbrk_base 0x8cff3000, was 0x8cfeb000, diff 32768`. `SSDC: OUT OF MEMORY: new of 32 KB (32768 bytes) by 8c1c98b2`.
  Caller `8c1c98b2` is `CTFileStream::Open_t(CTFileName const&, CTStream::OpenMode) [clone .constprop.0]`.
  Game thread stack high water 19,280 B of 65,536 B.
- `campaign-03-mips30-compressed-shadow-masks-32` simulation speed samples 73, 98, 100, 99, 100, 99%.
  Game thread stack high water 19,280 B of 65,536 B.
- Stock Hatshepsut regression replay `campaign-01-mips30-compressed-shadow-masks-16`. 60 s completed. Loading / gameplay peaks -2,472 KiB / -2,436 KiB.

The 32 MiB stationary pair holds the camera for 30 seconds after
NETRICSA to compare frame time and draw counts at the same view.

| Variant | Rendered frames | Gameplay peak | Last guest frame-time sample | Draw calls | Vertices |
| --- | ---: | ---: | ---: | ---: | ---: |
| Inline | 365 | +352 KiB | 75.2 ms | 173 | 7691 |
| Compressed | 364 | +28 KiB | 75.1 ms | 172 | 7712 |

The prior frame-time sample was 92.3 ms before compression and
101.0 ms with compression, with 8,702 and 8,762 vertices per frame
respectively. Both replays report 100% simulation speed in the
final status sample.

A separate 16 MiB diagnostic runs the combined changes and
logs archive window requests near the stock ceiling.
`campaign-03-mips30-zip-window-diagnostic-16` reports the last archive window
request before exhaustion as `32768 bytes for Models/Effects/HeatMaps/Fire02.tex (entry 32864 bytes)`.

## Tomb of Ramses Fire02.tex archive window

The paired replays use the same executable, 64 KiB game thread
stack, 30-polygon profile, archive payloads and movement input.
Only `Models/Effects/HeatMaps/Fire02.tex` changes ZIP method, in
`1_00c.gro`. Its 32,864-byte payload matches byte for byte. The
entry grows by 21,434 bytes on disc and the resulting CDI grows
by 25,666 bytes. The stream uses a 16 KiB window and skips the
inflater and its input buffer for stored entries.

| Fire02.tex ZIP method | RAM | Result | Loading peak | Gameplay peak | Gameplay GLdc capacity |
| --- | ---: | --- | ---: | ---: | ---: |
| Deflated | 16 MiB | Failed 3.0 s into gameplay | -76 KiB | -20 KiB | 128/8/176 |
| Deflated | 32 MiB | 60 s completed | -76 KiB | +220 KiB | 200/8/264 |
| Stored | 16 MiB | Failed 5.2 s into gameplay | -76 KiB | -12 KiB | 128/8/176 |
| Stored | 32 MiB | 60 s completed | -76 KiB | +212 KiB | 200/8/264 |

Heap peaks use the stock KOS ceiling. GLdc capacity is
opaque / punch-through / translucent in KiB.

- `campaign-03-mips30-fire02-stored-16`.
  `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfed000, diff 16384`.
  `SSDC: OUT OF MEMORY: new of 15 KB (15360 bytes) by 8c0b2b00`.
  Caller `8c0b2b00` is `RSRenderGroupInternal(ScenePolygon*, unsigned long)`.
- `campaign-03-mips30-fire02-stored-32`.
  Simulation speed samples 71, 99, 100, 100, 100, 100%.
- Stock archive-window diagnostic `campaign-03-mips30-fire02-window-diagnostic-16`. Failed 5.0 s into gameplay.
  `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfef000, diff 8192`.
  `GLdc: cannot allocate 8224 B for a polygon block`.

A second Flycast launch in each RAM mode uses the same stored
disc and executable images. Their SHA-256 digests are
`6c099be803ee303a28140108d09a79774231694a1dd41ec2e03bacf5cdb80441`
for the CDI and
`adae461715c54364cb6e70cc5bc7fa912a6d5ebeb20f8049bd0c0f8b18f6b9f7`
for the ELF.

- `campaign-03-mips30-fire02-stored-confirm-16`. Failed 5.2 s into gameplay. 41 frames during the gameplay window. Loading / gameplay peaks -76 KiB / -12 KiB.
  `Out of memory. Requested sbrk_base 0x8cff1000, was 0x8cfed000, diff 16384`.
  `SSDC: OUT OF MEMORY: new of 15 KB (15360 bytes) by 8c0b2b00`.
  Caller `8c0b2b00` is `RSRenderGroupInternal(ScenePolygon*, unsigned long)`.
  The first forward input was followed by movement from `(-11.50000 -16.99875 129.00000)` at render frame 487 to `(-11.49578 -16.99867 120.80769)` at render frame 499.
- `campaign-03-mips30-fire02-stored-confirm-32`. 60 s completed. 1090 frames during the gameplay window. Loading / gameplay peaks -76 KiB / +216 KiB.
