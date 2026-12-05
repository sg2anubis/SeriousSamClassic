# Serious Sam Dreamcast Project Board

**Goal** · Finish the campaign on a retail Dreamcast with stock 16 MiB RAM, using one known build that can survive fights, level exits, and returning to the menu.

**Current focus** · Retail stability in Karnak and the reported second-level crash. New CDI packaging stays paused.

## Now

| Task | Status | What counts as a pass |
| --- | --- | --- |
| Karnak launcher crash | FPSCR test passed on retail | On the next candidate build, repeat Tommy Gun → Grenade Launcher → Rocket Launcher → move forward. |
| Stop Game and re-enter Karnak | Menu memory fix passed in Flycast. Retail check pending. | Start Hatshepsut, choose Stop Game, then load Karnak from Custom Level. Reach gameplay, record remaining RAM, then choose Stop Game from Karnak and confirm the menu returns. |
| Karnak Werebull and single shotgun | Switch passed in Flycast with the combined makeover build. Retail check pending. | On retail, approach the first Werebull and switch to the single shotgun. Record the build used and capture the full crash screen if it fails. |
| Second-level retail ZIP crash | Reported after the big wave, likely Sand Canyon. Photo identifies `Sounds/Items/HealthLarge.wav` in `1_00c.gro`. Exact disc build and zlib error pending. | Identify the CDI, verify the archive member in that image, and replay the post-wave route through the large health pickup on stock hardware. |

## Next

| Task | What counts as a pass |
| --- | --- |
| Resume campaign validation | Play through real level exits with the player carried between maps on one known 16 MiB build. Record completed levels, minimum gameplay headroom, and any crash. |
| Reduce load time | Compare the same Karnak load and first launcher switch with two disc layouts using the same game and assets. Record load time and switch delay on retail. |
| Keep the Hatshepsut makeover as an optional trial | Compare the original and upgraded enemies at the same camera distance. Keep upgrades with a visible benefit and acceptable RAM and FPS costs on 16 MiB. |

## Parked

| Idea | When to reopen it |
| --- | --- |
| Split-zone loading at a locked door | First measure the geometry, textures, and models used exclusively by the area being left. The shadow-cache trial reclaimed 0 bytes. |
| `sqsend` | Revisit if a new profile identifies a submission bottleneck worth testing. The previous comparison was flat. |
| More collision fast paths | Use playback tied to simulation ticks before judging movement and damage parity. Claude is handling collision. |

## How we’ll use this board

- Record the build, commit, and switches with each test result.
- Keep detailed results in the benchmark notes and use this board for priorities and pass criteria.
- For a retail failure, record the disc or build, level, steps to reproduce, and a photo of the full crash screen.

[Claude and Codex handoff](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-handoff/HANDOFF.md)
