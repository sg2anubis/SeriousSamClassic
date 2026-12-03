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

## Releasing unused assets between worlds

Two stock 16 MiB diagnostic discs kept the campaign exit and world-loading
code intact. For a matched, shorter replay, both placed the final intro
teleport in Hatshepsut's exit hallway. Both then used controller input to
trigger the exit and close the statistics screen. They shared the same
80-polygon build settings and standard entity precache. The trial added a
stock release after clearing the departing world and before reading the
next one. The temporary copies of crossing entities continued to hold
their asset references.

| Measurement | Control | Early release |
| --- | ---: | ---: |
| Free texture VRAM at the start of Sand Canyon texture loading | 365 KiB | 1,911 KiB |
| Free texture VRAM at 75% of Sand Canyon model loading | 60 KiB | 1,333 KiB |
| Result | Guest reboot during model loading | Sand Canyon loaded and accepted movement |

The trial's live main RAM dropped from 5,883,304 B to 4,397,368 B at
the release point, a saving of 1,485,936 B. The heap break stayed at
`0x8cdc7000` while freed blocks became available for reuse. The
control printed GLdc's texture allocation and defragmentation message
before the reboot.

After Sand Canyon's briefing closed, the trial stayed in gameplay for
more than one minute and moved from Z −15.5 to Z −78.18. The observed
heap break reached `0x8cfdd000`, 140 KiB below the nominal stock ceiling
and 76 KiB below KallistiOS's heap boundary. These checkpoint runs used
the actual campaign exit. A full-route retest with the change ended in
the final Hatshepsut doorway, before reaching the transition.
