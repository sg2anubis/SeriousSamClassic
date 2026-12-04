# Karnak effect texture filtering

Stock 16 MiB Flycast replayed the prepared disc through input 18
of the Karnak fight tape. Both modes restored the same in-game
save state and held fire. Whole-sector reads and the prepared
archive were identical between modes. The loose world file was
opened with the original stdio buffer. `logreads` was disabled.
The phase timings used the runtime `profilephases` scopes.

## Hotspot choice

In the original path, the effect texture mip and filter scope
took 10.65 ms per frame in the first 2,400 VBlanks, including
10.45 ms in `FilterBitmap`. The view's measured model-frame
unpack and lighting work took 0.66 ms per frame combined in
`UnpackFrame`; the timed vertex and diffuse-surface preparation
loops took 0.90 ms. The rest of the model draw scope includes
submission and other model work. The texture filter was the
largest isolated, directly actionable operation among the
subscopes tested.

The effect trace identified the 32 by 64
`Models/Effects/Fire03/Fire.tex` using filter +4 with dynamic
mipmaps. It goes through `CTextureData::SetAsCurrent →
MakeMipmaps → FilterBitmap`. Water and the remaining filter
kernels keep their existing code paths.

## Exact +4 filter trial

The default-off `packedbitmapblur` switch runs the +4 scalar
interior calculation with two 16-bit channels in each 32-bit
word. Each channel has the original weights, addition of 7,
and high half of the product with 4,370. The bounded sum
cannot carry between the packed channels and the resulting
byte stays within the original clamp range. The original
edge and corner calculations and in-place row write order
remain in use.

A host comparison of the original and trial bitmap functions
matched all 16,800 cases byte for byte. Cases included in-place
and separate buffers, padded canvases, dimensions from 1 to
256, uniform channel extremes, randomized RGBA and other
filter modes. The trial preserves the original RGBA output.

## Matched checkpoint results

The controller and view were fixed for both restores. The averages
below use the three complete frame reports inside the first 2,400
VBlanks of each restore. The two runs continued for 3,600 VBlanks
to capture a full 30-second sampling window.

| +4 packed blur | FPS | Game ms/frame | Draw ms/frame | GLdc ms/frame | Filter ms/frame |
| --- | ---: | ---: | ---: | ---: | ---: |
| Off | 6.34 | 105.26 | 40.69 | 10.39 | 10.45 |
| On | 7.48 | 89.03 | 32.53 | 10.38 | 2.37 |

The filter took 8.09 ms less per frame (77%), accounting for
nearly all of the 8.17 ms drop in draw time. The FPS increase
was 18%. The simulation processed 17 more sequences in the
same 60-second hold, and the full entity hash matched at 66
of 145 common samples. The game-time figure is per rendered
frame and does not establish a simulation optimization.

The trial CDI SHA-256 was
`ce2fce071a79106655e4970923284fc5243c2f4a7ae2d2b0efe4e2c4f10a23c7`.

## Matched torch crop

A separate stock 16 MiB Flycast check used the later model-packing test disc
(`5958c3ab4a68c178db3de006a33e6f0384ea930b22d0840c2b027c4ffc2783fd`).
The warm Karnak save was restored, the torch was framed and the game paused.
The packed filter ran during the warm-up. The blur option was then toggled on,
off, and on again at the same paused simulation tick and camera placement.
All pixels in the three 640×480 RGB frames matched. The paused view can reuse
the already-uploaded texture. The host test above verifies newly generated
filter output.

| Off | On |
| --- | --- |
| ![Original torch filter](karnak-packed-blur-torch-off.png) | ![Packed torch filter](karnak-packed-blur-torch-on.png) |
