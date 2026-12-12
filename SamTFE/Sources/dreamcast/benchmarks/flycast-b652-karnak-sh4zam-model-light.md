# b652 SH4ZAM model-lighting trial

SH4ZAM built for the Dreamcast with the KallistiOS toolchain and the SH4 backend at revision `6b22b851ad9ca109049f956dbbbecf7c519c959f`. The default-off `sh4zammodellight` prototype replaced only the three-component lighting dot product in the four portable model-frame unpack loops. The linked function contained four `fipr` instructions. Lighting inputs, integer conversion, model geometry, and gameplay and collision code were unchanged. The trial added 268 bytes of ELF text compared with the preceding loading benchmark. Data and BSS sizes stayed the same. [SH4ZAM source](https://github.com/gyrovorbis/sh4zam/tree/6b22b851ad9ca109049f956dbbbecf7c519c959f)

Both stock 16 MiB Flycast arms restored one paused-and-resumed input-16 checkpoint and replayed the same 2,400 VBlanks. The table uses three complete timing windows, 483 frames per arm. The same busiest complete profiler window measured model unpack at 0.863 ms/frame off and 0.857 ms/frame on. Over all complete timings there was no meaningful measured speedup.

| Metric | Off | On |
| --- | ---: | ---: |
| FPS | 16.048 | 16.058 |
| Game ms/frame | 12.652 | 12.657 |
| Draw ms/frame | 37.552 | 37.552 |
| Total model ms/frame | 11.159 | 11.191 |
| Model unpack ms/frame | 0.816 | 0.818 |
| Peak break headroom | 624 KiB | 624 KiB |

Player state matched at all 185 common sampled ticks. Living health matched at 144 and living poses at 127. The active input replay still shows timing drift, so those sampled world states are not a proof of full simulation determinism.

The paused on/off/on capture held the same simulation tick and player placement. All 307,200 pixels matched, including the close enemy-region crop. The trial was removed after measurement to keep the build free of an additional dependency for this operation.

| Scalar control | SH4ZAM |
| --- | --- |
| ![Control model-light crop](karnak-sh4zam-model-light-off.png) | ![SH4ZAM model-light crop](karnak-sh4zam-model-light-on.png) |

Trial CDI SHA-256 `c0a1ffabdf43e29463e87ca520c6111d571e42ff4d338e5eff5cbe12b0709ea5`.
