# Karnak model phases and fused diffuse packing

Stock 16 MiB Flycast, Normal, fast GD-ROM, Release SH-4 build with compact segmented GLdc lists and a 48 KiB game stack. The disc uses the verified campaign native-texture archive from the previous queue item. It starts Karnak directly, replays inputs 1–18 with `please god` and `please giveall`, and saves a warm checkpoint. For the A/B, both arms restore the same slot in the same executable and hold the trigger for 3,600 VBlanks. `profilephases`, `profile`, `brushstrips`, `directbrushes`, `inlinebrushbounds` and `reuseindexeddefaults` were enabled in both arms.

## Model phase breakdown

This separate instrumentation-only control used CDI SHA-256 `7c524e2355b3e0176b6d9427ab7d1b0513464bd478e9fe281cff2cb693518e8f`. The table averages 192 rendered frames from complete frame reports in one warm 30-second sampling window. It recorded 9.59 FPS, 46.79 ms game, 44.90 ms draw, and 11.80 ms GLdc per frame.

| Model phase | Elapsed ms/frame |
| --- | ---: |
| Delayed model rendering, inclusive | 19.732 |
| GLdc calls inside delayed models, inclusive | 3.079 |
| Delayed models outside GLdc | 16.653 |
| Frame unpack, animation interpolation and vertex shades | 0.726 |
| View transform setup and model-view state | 0.190 |
| Model light lookup and light-vector setup | 0.295 |
| Distance, stretch and model mip selection | 0.057 |
| Model bounds for rejection, fog and shadows | 0.032 |
| Vertex gathering and diffuse attribute preparation | 1.080 |
| Rendering setup, inclusive | 0.988 |
| Delayed model sorting | 0.332 |

Setup contains some of the other rows. The mip probe covers the choice of model geometry mip. Detailed texture-layer decisions stay inside the enclosing draw phases. Bounding-box work is separately timed. GLdc's model draws include primitive clipping, transform and submissions, so 3.079 ms is the combined budget for those operations. The draw-wide dynamic effect mip scope recorded 10.72 ms/frame, including 10.53 ms/frame in bitmap filtering. That scope includes other draws and can overlap models. The earlier `packedbitmapblur` trial targets that filtering.

## Trial

`fusemodelpack`, off by default, combines two passes over a model surface into one. Each UV uses the old scale multiply. The color uses the original diffuse multiplication or the original fullbright color with its overbright adjustment. Fog and haze attenuation still runs after packing, and texture, draw and surface order are the same. The trial uses the existing destination arrays and allocates zero heap bytes. The option occupies a four-byte symbol and the measured ELF text grew by 548 bytes.

A host test extracted the trial loop and the engine's RGB multiplication, compared against the separate loops, and matched the complete UV and color buffers for 3,072 surfaces and 391,728 vertices. It exercised shaded and fullbright surfaces, the overbright adjustment, mappings with repeated and out-of-order vertices, zero-length surfaces, padding and special UV values. The position gather is shared by both modes.


## A/B from the same checkpoint

The A/B CDI SHA-256 was `5958c3ab4a68c178db3de006a33e6f0384ea930b22d0840c2b027c4ffc2783fd`. Five complete frame reports in each arm begin 530 VBlanks after restore and end 3,530 or 3,537 VBlanks after restore. Values are weighted by the rendered-frame counts.

| Mode | Frames | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Model pack ms/frame | Heap headroom |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Off | 480 | 9.563 | 47.642 | 44.259 | 11.496 | 1.040 | 244 KiB |
| On | 482 | 9.588 | 47.502 | 44.174 | 11.493 | 0.954 | 244 KiB |

Model packing improved by 0.086 ms/frame, or 8.3%. Overall drawing improved by 0.085 ms/frame. The frame-rate difference was 0.26%, which is too small to establish a meaningful fight-wide gain from one replay. The first 2,400 VBlanks also showed a packing drop from 1.044 to 0.962 ms/frame. Both arms peaked at a heap break of `0x8cfb3000`, leaving 244 KiB to the stock safety ceiling at `0x8cff0000`. Both ended at player health 100. The full entity-and-player fingerprints matched in 228 of 287 common sampled simulation sequences. VBlank probes can sample mid-tick, and the two arms ended one simulation sequence apart. The trial updates render arrays only.


### Matched renders

After the enabled replay, the player was paused with the view and simulation tick fixed. The option was toggled on, off, and on again while the scene redrew. All three 640×480 RGB images matched at every pixel. The crop contains a frozen combat flash and the visible portion of the weapon model.

| Off | On |
| --- | --- |
| ![Packing off](karnak-fuse-model-pack-off.png) | ![Packing on](karnak-fuse-model-pack-on.png) |

The trial remains opt-in. The worktree was tested in Flycast on stock RAM.
