# Karnak all-trials replay and moving soak

Stock 16 MiB Flycast, Normal, fast GD-ROM, compact segmented GLdc and the verified campaign texture archive. Both arms used the same warm Karnak checkpoint from input 18 on the existing disc at `b24b719` (CDI SHA-256 `26c22acfb543aafb83172d57a0accf70008bb098b23cb1297c67a175bd09c534`). Each arm restored slot 9 and held fire for 3,600 VBlanks. The harness disabled `profile`, `profilephases`, the model budget probes and `logreads` in both arms. It toggled `brushstrips`, `directbrushes`, `inlinebrushbounds`, `reuseindexeddefaults`, `packedbitmapblur`, `fusemodelpack` and `batchscancounters` together immediately after each restore.

## Warm fight

The table weights the five complete timing records in each arm by rendered frame count.

| Bundle | Frames | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Minimum headroom |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| All off | 331 | 6.564 | 92.852 | 46.821 | 14.545 | 236 KiB |
| All on | 350 | 6.936 | 100.123 | 31.083 | 10.613 | 236 KiB |

Draw time fell by 15.74 ms per frame (33.6%), and GLdc time fell by 3.93 ms (27.0%). The measured rate rose 5.7%. The early three complete timing records also showed a drawing reduction, from 46.899 to 30.930 ms/frame. The fight trajectories diverged after the shared restore. The player tick, placement and health matched in 3 of 98 common sampled sequences, and one full entity trace matched. The comparison gives the observed game and FPS averages for these runs. Drawing time is the more consistent A/B signal.

The paused on/off/on captures used one fixed game tick and camera. All RGB pixels matched in all three 640×480 frames. The paused renderer can reuse the previously generated effect texture. The independent packed-filter test covers fresh filter output.

| All off | All on |
| --- | --- |
| ![All trials off](karnak-all-trials-off.png) | ![All trials on](karnak-all-trials-on.png) |


## Ten-minute moving soak

A separate restore with all seven switches enabled completed **36,000 VBlanks** (10 minutes of emulated time) and rendered **24,016 frames** in Karnak. It moved using the Dreamcast's digital forward, reverse and strafe controls, turned, fired, and replenished ammo with `please giveall`. God mode allowed the same run to continue after hits. The sampled location covered X 660.50–682.50 and Z 2051.52–2088.50 around the combat corridor. The HUD score advanced from 5,800 at minute one to 10,400 by minute eight.

The heap break peaked at `0x8cfb5000` (236 KiB to `0x8cff0000`). The 300 position checkpoints, nine minute-by-minute captures and serial log showed the run finishing without a crash or allocator failure. The sampled images showed no visible rendering defect. The soak includes quieter stretches and close-up walls, so its frame rate is separate from the warm-fight A/B. The seven switches stay opt-in for the hardware test.

![Karnak moving soak after two minutes](karnak-all-trials-soak.png)
