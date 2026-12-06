# Karnak Fire03 mip and filter cadence

`CTextureData::SetAsCurrent` checks the effect's last update against `CTimer::CurrentTick()`. An ordinary bind during the same tick reuses the current effect image. When the tick differs, `CTextureEffectGlobal::Animate` advances the effect and marks the new tick, then `Render` generates a new base image and requests an upload. Dynamic mip generation and filtering run when the effect needs an upload. Forced uploads are a separate route to that work.

A diagnostic-only build counted the 32×64 `Models/Effects/Fire03/Fire.tex` binds, fresh effect renders and mip calls. It compared each fresh base image with the previous fresh image before in-place filtering, using all 8,192 RGBA bytes. Repeated bindings, multiple mip calls in a rendered frame, and forced uploads had separate counters. The diagnostic ran with the existing `packedbitmapblur` and dynamic mipmaps enabled on stock 16 MiB Flycast. It used the prepared campaign archive and an isolated Karnak replay. Diagnostic CDI SHA-256 `7f6cef77bf50a1a28d572675c97d96c9d580f4a526f730550bcc2980f5589d85`.

## Measured cadence

The harness replayed the Karnak movement tape through input 18, held fire from the warm view, released it for a short settling period, then paused and resumed the game. Rows show differences between cumulative samples inside each interval, excluding the pause and resume input boundaries.

| Interval | Effect tick, start to end | Binds | Draw frames with binds | Fresh effect images | Mip/filter passes | Identical fresh images |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Active and settling | 36.750–99.701 | 4,768 | 944 | 944 | 944 | 0 |
| Paused | 99.901–99.901 | 3,264 | 652 | 0 | 0 | 0 |
| Resumed | 100.052–129.703 | 2,400 | 480 | 480 | 480 | 0 |

The full captured trace recorded 11,424 binds, 1,652 fresh images and 1,652 mip/filter passes. All 1,651 comparable fresh images differed from their predecessors byte for byte. The trace recorded zero same-tick mip calls and zero forced uploads of this texture. The paused renderer continued binding and using the uploaded image while the effect tick stayed fixed. The diagnostic peak was `0x8cfab000`, 276 KiB below the stock heap ceiling.

The existing tick check already eliminates redundant binds from Fire03's mip and filter workload. A repeat cache based on unchanged source pixels has zero measured opportunities in this replay. The remaining measured 2.6 ms is processing newly generated pixels. This cadence test covers the 32×64 Fire03 effect and the recorded settings.
