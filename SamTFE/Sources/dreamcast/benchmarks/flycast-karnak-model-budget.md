# Karnak delayed model rendering budget

Most of the previously unassigned model time is texture handling. In the detailed stock 16 MiB Flycast replay, texture selection, generation and upload inside the delayed model renderer occupied **13.245 ms per frame** of the **15.622 ms outside GLdc**. Dynamic mip generation and filtering alone occupied **10.719 ms**. The effect trace named `Models/Effects/Fire03/Fire.tex`, a 32×64 texture with dynamic mipmaps and filter +4.

## Same-checkpoint replay

The test used CDI SHA-256 `26c22acfb543aafb83172d57a0accf70008bb098b23cb1297c67a175bd09c534` on stock 16 MiB Flycast, Normal, fast GD-ROM. The disc contained the verified campaign archive and used the compact GLdc display lists and a 48 KiB game stack. `profile`, `brushstrips`, `directbrushes`, `inlinebrushbounds` and `reuseindexeddefaults` were enabled throughout. Each arm restored the same state after Karnak input 18 and held fire for 3,600 VBlanks. Each row weights the five complete timing reports within its replay by rendered frames.

| Mode | Frames | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Model total ms/frame | Model outside GLdc ms/frame |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Coarse, original blur | 302 | 5.966 | 115.825 | 39.416 | 10.573 | 17.195 | 15.320 |
| Detailed, original blur | 304 | 6.006 | 115.050 | 39.784 | 10.538 | 17.502 | 15.622 |
| Detailed, packed blur | 352 | 6.997 | 99.387 | 31.596 | 10.552 | 9.355 | 7.457 |

`profilemodeltotal` leaves only the enclosing delayed-model phase active. `profilemodelbudget` measures the nested model work and suppresses the general fine probes so visibility and other instrumentation stay out of this comparison. Both options are off by default. The detailed pair kept 236 KiB to the stock heap ceiling, as did the coarse arm. The detailed probe adds about 0.30 ms to the measured model budget on this route, far smaller than the texture time.

## Detailed attribution

| Scope | Original ms/frame | Packed blur ms/frame | Relationship |
| --- | ---: | ---: | --- |
| Delayed model list outside GLdc | 15.622 | 7.457 | Enclosing renderer |
| Per-entity model path outside GLdc | 14.973 | 6.812 | Includes setup and view |
| `RenderModel_View` outside GLdc | 14.134 | 5.983 | Includes texture, surfaces and packing |
| `CTextureData::SetAsCurrent` in model rendering | 13.245 | 5.110 | Includes the two effect scopes below |
| Effect mipmaps and filtering | 10.719 | 2.565 | Inside texture setup |
| Effect animation and output generation | 0.717 | 0.721 | Inside texture setup |
| `RenderOneSide` outside GLdc | 0.122 | 0.121 | Surface traversal and state before submission |
| Vertex unpack and shade generation | 0.163 | 0.164 | Inside model view |
| Vertex and diffuse packing | 0.325 | 0.312 | Inside model view |
| Model setup, inclusive | 0.324 | 0.322 | Overlaps transform, lights and mip choice |
| Attachment rendering outside GLdc | 0.062 | 0.060 | Overlaps model view |
| Model and simple shadows outside GLdc | 0.007 | 0.007 | Includes batched simple-shadow submission |
| Delayed model sorting | 0.208 | 0.209 | Inside the enclosing renderer |

Scopes overlap. Haze and fog overlay draws and weapon-flagged delayed models contributed zero samples in this view. The first-person draw sits outside the delayed-model scope.

The existing `packedbitmapblur` option removed **8.154 ms/frame** from the effect mip phase. Overall draw time fell by **8.188 ms/frame**, GLdc time stayed within 0.014 ms/frame, and the rendered rate rose about **16.5%**. The higher render rate changes the game-time-per-rendered-frame average. This trial establishes a texture processing gain. The existing option remains off by default.

The [earlier blur benchmark](flycast-karnak-packed-bitmap-blur.md) includes the byte-identical host filter test and the matched paused torch crops.
