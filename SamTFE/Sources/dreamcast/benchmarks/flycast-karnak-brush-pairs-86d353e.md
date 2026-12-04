# Karnak paired brush triangle trial

Both runs used stock 16 MiB Flycast, New Game on Normal, the README campaign disc recipe, Karnak's `flatshadows weaponcachepressure` overrides, and Fast GD-ROM. The same 44 controller actions were replayed from the earlier [Karnak fight](flycast-karnak-profile-82dccde.md) after `please god` and `please giveall`. Both replays finished their input tape at VBlank 39,732 without an allocation failure. Neither replay was a level completion attempt. The continuous campaign checkpoint remains in Dunes.

The build was based on profiler commit `86d353e` merged into `dreamcast-memory-16mb` at `0452ca9`, with the trial source changes applied. It used a 48 KiB game stack, compact segmented GLdc, and `DC_PROFILE=OFF` for the older engine timers. The new sampler was enabled by `profile` on both discs. The same executable was used for both. The candidate disc added `brushstrips`.

| Artifact | SHA-256 |
| --- | --- |
| Matching ELF | `3f41b1a5262c50ade80ee33e6a178241f635463fd2718f8aee0a7562dda56616` |
| Control CDI | `e29dfb85ec5e3bd5af6051b0ddfe4ceda488bb74a31bd1e0c5f2818461156cd4` |
| Strips CDI | `58e4bab25579ccd8f775bf50d3d2999ce902c3f2d67d93e9f5220f802a3c6d35` |

## Fight results

Frame rate and minimum headroom use the same 49-second sampled segment, VBlanks 36,720–39,660. GLdc draw time and brush totals use the four complete 10-second timing reports within that segment. Weighted draw time uses the number of frames in each report. Brush list records include polygon headers and vertices. The input counts cover all marked brush batches, including material passes that remain triangles.

| Metric | Control | Paired indices |
| --- | ---: | ---: |
| FPS over the sampled segment | 8.51 | 9.04 |
| GLdc draw time per frame | 17.87 ms | 15.85 ms |
| Minimum heap-ceiling headroom | 728 KiB | 728 KiB |
| Frames in complete timing reports | 352 | 373 |
| Original brush input indices | 122,541 | 118,896 |
| Original brush input indices per frame | 348.13 | 318.76 |
| Packed brush list records | 126,363 | 113,009 |
| Packed brush list records per frame | 358.99 | 302.97 |
| Converted pairs | 0 | 4,760 |
| Near-plane pairs left as triangles | — | 2,191 |

The paired-index replay averaged 11.3% less time in GLdc draw calls and 6.2% more frames per second. Different frame counts and visibility account for some of the difference in raw records. The candidate's own counter attributes 9,520 omitted vertex records to the converted pairs, or 7.8% of the records that its draw stream would otherwise have queued. At 32 bytes each that is 297.5 KiB of record traffic across the four intervals. The allocator's lowest headroom stayed the same.

## Winding and clipping

The trial recognizes two consecutive triangles with a shared, oppositely directed edge and four distinct indices. It emits four indices before GLdc generates vertices. It applies to filled, smooth-shaded opaque brush batches with no active scissor or GL lighting. The original triangle stream handles a pair if any of its four positions fails GLdc's near-plane test. GLdc retains its existing material order, polygon lists, and PowerVR submission.

The host check exercised all nine cyclic rotations of the two input triangles, inconsistent winding, degenerate triangles, a near-plane rejection followed by a valid pair, a trailing triangle, and the maximum 510-index chunk.

For each image comparison, game simulation was paused at one position. The same Flycast process rendered the view with pairing enabled and disabled, with the pose and image checked after each toggle. The two views yielded zero differing RGB pixels at 640 × 480. Both views had confirmed near-plane rejections while pairing was active.

| View | Paired strips observed | Near-plane pairs retained | Differing pixels |
| --- | ---: | ---: | ---: |
| Torchlit corridor and doorway | 657 | 45 | 0 |
| Close wall and floor seam | 60 | 24 | 0 |

Both views were at approximately `(671.00, 3.00, 2045.31)`. The corridor view was at yaw −96.5° and pitch 0.3°. The wall view was at yaw 47.1° and pitch −51.2°. The matching PNG hashes were `62c071fafb9c8ea868f49927172cfde847a3823d9b78963952e52de51eb7b562` and `2458e75f04e645987b3a9be328267998e6d391d7a600a71197a208275b62d32d`, respectively. This scene used the full viewport. The scissored case kept its original draw path and contributed zero input indices to these captures.

## Updated sampler

In the matched fight window at VBlanks 37,824–39,620, the control logged 3,674 samples and the trial logged 3,687. `_ieee754_sqrt` accounted for 2.6% in both. The earlier `82dccde` fight report showed 5.2% across two windows. The executable now contains native SH-4 `fsqrt` instructions and the sampled libm routine still appears. The different windows and builds limit the comparison to observed shares.

The loading profile was identical across the selected fifteen 30-second windows. Semaphore waits represented 63.8% of 71,378 samples. The largest reported wait chain was `irq_inside_int <- cdrom_poll <- syscall_gdrom_check_command` at 60.1%. The strip trial left loading behavior alone.

`brushstrips` remains opt-in for this trial. The measurements come from one stock-RAM Flycast A/B and two paused views.
