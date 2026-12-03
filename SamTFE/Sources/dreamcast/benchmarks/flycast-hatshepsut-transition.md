# Hatshepsut to Sand Canyon on stock RAM

Replay `hatshepsut-transition80-tourist-16` started a new Tourist campaign
through the normal New Game menu. It used the 80-polygon model threshold
and standard entity precache. The test disc used digital controller
bindings for timed replay input. It used the stock worlds and the same
engine as the Fire02 confirmation.

The player made it through the guarded door and pool, picked up the
shotgun, and crossed the final exit. The statistics screen showed
Hatshepsut complete in 14:17 with a score of 3,700. Closing the screen
started loading the next world in the same session. The guest rebooted
after the 75% model-loading marker, before reaching Sand Canyon gameplay.
The capture recorded the reboot and last observed heap break. The
allocation or exception that caused the reboot was unobserved.

| Phase | Highest observed heap break | Distance below stock RAM ceiling |
| --- | ---: | ---: |
| Hatshepsut startup through first controllable frame | `0x8ce83000` | 1,524 KiB |
| Hatshepsut gameplay through the exit | `0x8ced4000` | 1,200 KiB |
| End-of-level statistics | `0x8cf2b000` | 852 KiB |
| Next world loading before reboot | `0x8cf60000` | 640 KiB |

After clearing the departing world, the next load reported 511 GL
texture names in use and 817 KiB of sound RAM still occupied at the first
texture-loading progress screen. At 75% of model loading the progress
display reported 41 KiB of texture VRAM left. This run measures a warm
campaign transition. Earlier direct-start Sand Canyon replays completed
the first gameplay minute on 16 MiB.
