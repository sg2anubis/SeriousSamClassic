# Karnak clip projection reuse on stock 16 MiB

Both exact caches cost more time than they saved on this replay. The start placement box repeated often, but constructing it took about 0.045 ms per frame. Full sphere endpoint reuse was rare. The two prototypes were removed after measurement.

## Method

Each candidate ran in one Flycast executable with the candidate switch off and on, first with phase timing and sampling enabled, then with both disabled. Each arm restored the same warmed Karnak save state and replayed 2,400 VBlanks of the same input, following the input-16 no-fire warm-up. The two binaries used different save states. Compare switch settings within each trial. The steady windows in these runs averaged 0.40–0.47 ms per frame for projection with reuse off, below the earlier 5.3 ms busy-window figure.

The broad `reuseclipprojections` prototype memoized each endpoint independently, including its relative transforms and sphere centers, for shapes with at most eight spheres. It also cached both placement boxes using the first and last spheres consumed by the original box calculation. The `reuseclipstartbox` prototype cached only the starting placement box. Both keyed on the tick, exact placement and relevant sphere bytes, and entity identity. Slide retries can change the destination even with rotation held fixed. The target code additionally checked the floating-point status and bypassed the cache when FP exception traps were enabled. [Renesas SH-4 Software Manual, §6.3.2](https://www.renesas.com/en/document/mas/sh-4-software-manual?language=en#page=147)

Host checks compared the cached and uncached output bit-for-bit in 24,576 cases per prototype. The host harness mocked FPSCR. The Flycast checks showed matching player state and living health at all paired profiled checkpoints, with living poses matching at 160/175 broad and 214/217 start-box checkpoints. Unprofiled combat diverged more. Use the timed replay to assess cost and the host check to validate the exact arithmetic.

## Results

| Trial | Timing and sampler | FPS off → on | Game ms/frame | Draw ms/frame | Peak break headroom |
| --- | --- | ---: | ---: | ---: | ---: |
| Broad | On | 17.133 → 17.018 | 6.581 → 7.007 | 39.071 → 39.044 | 220 → 220 KiB |
| Broad | Off | 18.315 → 18.191 | 5.859 → 6.214 | 35.846 → 35.871 | 220 → 220 KiB |
| Start box | On | 16.842 → 16.831 | 7.377 → 7.468 | 39.159 → 39.159 | 248 → 248 KiB |
| Start box | Off | 18.105 → 18.043 | 6.424 → 6.540 | 36.032 → 35.992 | 248 → 248 KiB |

Headroom uses the observed heap high-water break against 0x8cff0000. The broad prototype added 4,256 bytes of ELF text and 2,080 bytes of BSS. The start-box prototype added 1,216 bytes of text and 256 bytes of BSS. Both caches used static storage.

| Candidate measurement | Hits / lookups | Hit rate | Profiled phase, ms/frame off → on |
| --- | ---: | ---: | ---: |
| Broad placement boxes | 2,110 / 7,562 | 27.9% | Included in clip construction |
| Broad sphere endpoints | 250 / 115,802 | 0.22% | Projection 0.403 → 0.768 |
| Start box only | 1,563 / 4,270 | 36.6% | Clip construction 0.045 → 0.049 |

The counters cover three complete enabled timing windows per trial. The first partial observation after restoring the checkpoint was excluded. Placement-box hits establish reuse across clip constructors in the same tick. The counters combine recursive retries with separate clip attempts.

Replay CDI SHA-256 values:

- Broad: `0e2fa56737b3ab85fac7140c9f9da8d484fac7909e513e7d08d792c9ea91909a`
- Start box: `ca2ef6a842483cefef329e55a9189d3a141e505da92ac83089d03a1ed01103bf`
