# b652 campaign ADPCM loop boundaries

An offline scan found **69 looping SoundHolder placements in 274 SoundHolder records** across all 15 shipped campaign worlds. These refer to 31 distinct WAVs. Another 17 WAVs came from compiled entity and weapon loop call sites. The inventory resolves the state dictionary and reads the actual SoundHolder loop Boolean; it covers both auto-start and triggered placements. A compiled call site establishes that a loop can be requested, while the scan does not establish that a particular enemy or attack fired during a playthrough.

Every available clip was encoded by the port's `adpcm_sounds.py` routine. A second pass decoded only the playable nibbles, excluding alignment padding, with the matching Yamaha arithmetic. Predictor and step begin at **0 and 127**. The signed end predictor is its delta from start, and the step delta is final step minus 127. The estimated PCM jump is the absolute difference between the first and last decoded samples when the decoder starts the loop from the original state. The full inventory includes sample counts, rates, state values, and source maps. [All loop measurements](./b652-adpcm-loop-census.tsv)

The port requests ordinary AICA ADPCM with start sample zero. Flycast's ordinary ADPCM path restores the predictor and quantizer saved at the loop start, while the streaming ADPCM path carries its decoder state. The endpoint delta is relevant even with a restored state, because the output sample can still jump at the wrap. The table ranks by decoded sample jump. This is an offline prediction of the seam, without playback or hardware validation. [Flycast decoder and loop handling](https://github.com/flyinghead/flycast/blob/master/core/hw/aica/sgc_if.cpp#L1041-L1078) · [Halo audio comparison](https://github.com/JiltedValkyrie/dc-forerunner/blob/d6d6e0cb6cc4525798e8b27429c2687ee8dd4288/docs/AUDIO.md)

| WAV | End predictor | End step | Step delta | First PCM | Estimated jump |
| --- | ---: | ---: | ---: | ---: | ---: |
| `Sounds/Player/Underwater.wav` | -7005 | 1342 | 1215 | -238 | 6767 |
| `Sounds/CutSequences/Intro/PortalLightning.wav` | -5720 | 2718 | 2591 | -111 | 5609 |
| `Sounds/Ambience/Night.wav` | 3860 | 3389 | 3262 | 238 | 3622 |
| `Models/Weapons/MiniGun/Sounds/Rotate.wav` | 3675 | 9552 | 9425 | 238 | 3437 |
| `Sounds/CutSequences/Elevator/Elevator.wav` | 1959 | 2046 | 1919 | -206 | 2165 |
| `Sounds/CutSequences/Elevator/ForceField.wav` | 1820 | 8658 | 8531 | -238 | 2058 |
| `Sounds/Doors/DoorLoop.wav` | 1833 | 2060 | 1933 | -79 | 1912 |
| `Sounds/CutSequences/SpaceShip/LaserBeam.wav` | -2077 | 3916 | 3789 | -238 | 1839 |
| `Models/Enemies/Walker/Sounds/Sergeant/Walk.wav` | -1455 | 813 | 686 | 238 | 1693 |
| `Sounds/Ambience/WindHowling.wav` | 1837 | 306 | 179 | 238 | 1599 |

The code also names Dragonman `Fire.wav` and Flame's `Sounds/Fire/Fire4.wav`, which were absent from the staged archives. Dynamic music is outside this WAV audit. No game code or assets were changed.
