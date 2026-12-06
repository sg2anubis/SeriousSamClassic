# Serious Sam Dreamcast Project Board

**Goal** · Finish the campaign on a retail Dreamcast with stock 16 MiB RAM, using one known build that can survive fights, level exits, and returning to the menu.

**Current focus** · Retail stability in Karnak and the reported second-level crash. New CDI packaging stays paused.

## Now

| Task | Status | What counts as a pass |
| --- | --- | --- |
| Karnak launcher crash | FPSCR test passed on retail | On the next candidate build, repeat Tommy Gun → Grenade Launcher → Rocket Launcher → move forward. |
| Stop Game and re-enter Karnak | Exact makeover CDI passed Hatshepsut → Karnak → Stop Game on 16 MiB Flycast, with 84 KiB of heap growth room. Retail pending. | Start Hatshepsut, choose Stop Game, then load Karnak from Custom Level. Reach gameplay, record remaining RAM, then choose Stop Game from Karnak and confirm the menu returns. |
| Karnak Werebull and single shotgun | Switch passed in Flycast with the combined makeover build. Retail check pending. | On retail, approach the first Werebull and switch to the single shotgun. Record the build used and capture the full crash screen if it fails. |
| Second-level retail ZIP crash | Exact makeover CDI and all 2,267 archive CRCs passed. The isolated large-health spawn completed all 13 reads on 16 MiB Flycast. A short ZIP error display passed an emulator test. Retail cause remains open. [Bug report](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/sand-canyon-retail-zip-bug.md). | Confirm the full post-wave route and capture the ZIP reason if the original disc fails again. [Benchmark](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-healthlarge.md). |

## Next

| Task | What counts as a pass |
| --- | --- |
| Automated campaign handed back to the owner in Metropolis. Eight native exits verified and Metropolis’s exit pending. The 15-minute checks and automated controller are stopped. [FPS, RAM and failure report](https://github.com/sg2anubis/SeriousSamClassic/blob/285f11ab3cd5b501326100324cfa53858fff9bb9/SamTFE/Sources/dreamcast/benchmarks/makeover-campaign-handoff-2026-12-06.md). Hatshepsut, Sand Canyon, and Tomb of Ramses completed via real exits. The stock makeover build entered Valley of the Kings through the Tomb exit. Flycast later exited in Valley, and the same disc resumed from Valley’s VMU with live waypoints. Both Ankhs and the final encounter passed. A Single Shotgun frame allocation stopped the guest on the east bank during weapon cycling. [Valley OOM](https://github.com/sg2anubis/SeriousSamClassic/blob/cf3dcc8d9a6acc2bf05773deb8027830d9b149b0/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#valley-east-bank-weapon-cycle-oom). The Single Shotgun now equips on the stock 16 MiB east-bank retest with Valley weapon-cache pressure enabled. The heap had 308 KiB of growth room, and the largest sweep freed 742 KiB. The setting is on the memory branch, with a fresh-disc and retail retest pending. Valley completed through its native collapsing bridge exit and reached gameplay in Oasis with the player carried over. Oasis completed through its normal exit into Dunes with 228 KiB of sampled growth room, and Dunes also completed through its native Suburbs exit in the same run. Suburbs completed into Sewers. After the Flycast host exit, the Sewers VMU replay passed the first switch, Reptiloid gate and final pool, then triggered its native Metropolis exit at VBlank 119936. Minimum sampled Sewers gameplay growth room was 5,876 KiB on the resumed leg. Metropolis passed the four-scarab gate and timed bridge. After a pit death, Stop Game and VMU Continue restored Metropolis in the same 16 MiB Flycast process at 2,240 KiB of stock heap growth room. The level exit remains pending. [Continue retest](https://github.com/sg2anubis/SeriousSamClassic/blob/384da891897ed9ffb0d2785b77b745ca58f6bc66/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#metropolis-spike-pit-and-native-continue-recovery). [Sewers exit evidence](https://github.com/sg2anubis/SeriousSamClassic/blob/a84998a9cb410c4001cad26a39c20a2f48ad8337/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#sewers-completed-through-the-native-metropolis-exit). [Suburbs exit evidence](https://github.com/sg2anubis/SeriousSamClassic/blob/ea60001542c5806a63c4d7b636244b18a30409d5/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#suburbs-completed-through-the-native-sewers-exit). [Oasis exit evidence](https://github.com/sg2anubis/SeriousSamClassic/blob/4346e2b4c146bfe8dc0b5cf38ea09d53ce33b0fc/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#oasis-completed-through-the-native-dunes-exit). The optional Moon Mountains branch is still pending. [Valley exit evidence](https://github.com/sg2anubis/SeriousSamClassic/blob/99815693f6d40e81975ac830cd2ea1e7dc5a9ebd/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#valley-completed-through-the-normal-oasis-exit). [Retest](https://github.com/sg2anubis/SeriousSamClassic/blob/3d0337b47d52c5b9eca19a91d8cf7aa3a7991242/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#valley-east-bank-weapon-cache-pressure-retest). Flycast also exited near the third Metropolis scarab with 1,996 KiB stock heap growth room and no guest fault. The same CDI resumed from the Metropolis VMU checkpoint, with a host exit-code watcher attached. [Metropolis host exit](https://github.com/sg2anubis/SeriousSamClassic/blob/fa2d56894d115ca64f5a5003e2dbf5d313030055/SamTFE/Sources/dreamcast/benchmarks/flycast-unexpected-process-exit.md#metropolis-recurrence-near-the-third-scarab). The host exit remains open. The game and its controller and watcher processes all stopped during the next idle gap. A separate run stopped at ten emulated minutes. Host tooling lifetime is the leading explanation, with the exact termination mechanism still open. [Comparison](https://github.com/sg2anubis/SeriousSamClassic/blob/82b236e7f5a9d3e2c99d439104fd8ca7f50f758b/SamTFE/Sources/dreamcast/benchmarks/flycast-unexpected-process-exit.md#host-tooling-lifetime-comparison) [Bug report](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/flycast-unexpected-process-exit.md). [Campaign benchmark](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md). | Play through real level exits with the player carried between maps on one known 16 MiB build. Record completed levels, minimum gameplay headroom, and any crash. |
| Reduce load time | Compare the same Karnak load and first launcher switch with two disc layouts using the same game and assets. Record load time and switch delay on retail. |
| Keep the Hatshepsut makeover as an optional trial | Compare the original and upgraded enemies at the same camera distance. Keep upgrades with a visible benefit and acceptable RAM and FPS costs on 16 MiB. |
| Stable build candidate | One CDI (commit, switches and SHA-256 recorded) passes every Now item on retail. It becomes the reference build that later tests compare against. |
| Replays tied to game ticks | Passed the timing-only control on 16 MiB Flycast. The 5 µs-delay arm and the repeat baseline both matched all 720 authoritative CRCs. Use this method for the next parity check. [Benchmark](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-memory-16mb/SamTFE/Sources/dreamcast/benchmarks/karnak-tick-locked-replay.md). |

## After a stable build (fixing and looks)

| Task | Owner | What counts as a pass |
| --- | --- | --- |
| Metropolis alley slowdown | Codex | Recreate the crowded bend on a stock 16 MiB run and profile the game and render threads. The campaign observed 1.2 FPS. The VMU replay reproduced 1.5–1.6 FPS with 2,508 KiB of allocator growth room. Game logic took 552 ms of a 665 ms frame. [Benchmark](https://github.com/sg2anubis/SeriousSamClassic/blob/7970f96cb993057da17fa4cefc32583c6888cc92/SamTFE/Sources/dreamcast/benchmarks/makeover-full-campaign-16mb.md#metropolis-alley-performance-issue-on-the-stock-memory-route). |
| Big-fight speed (collision) | Claude | After tick-tied replays exist: a measured FPS gain in the Karnak fights with identical gameplay. |
| Controls for Alpha | Claude | Every NETRICSA message reachable on the pad; weapons picked from one D-pad button (controls plan on the roadmap whiteboard). Owner approves the layout. |
| Enemy and weapon looks | Codex | Owner picks from side-by-side shots: Hatshepsut makeover, 64x64 VQ launcher textures, rounder rocket launcher. Each kept upgrade has its RAM and FPS cost recorded. |
| Music | open | Music plays in a level without stalling disc loads (it's silent now). Decide CD audio vs streamed ADPCM first. |
| VMU next-build picks | VMU chat | The green picks on the roadmap whiteboard, merged from `dreamcast-vmu` with no FPS cost. |

## Parked

| Idea | When to reopen it |
| --- | --- |
| Split-zone loading at a locked door | First measure the geometry, textures, and models used exclusively by the area being left. The shadow-cache trial reclaimed 0 bytes. |
| `sqsend` | Revisit if a new profile identifies a submission bottleneck worth testing. The previous comparison was flat. |
| More collision fast paths | Use playback tied to simulation ticks before judging movement and damage parity. Claude is handling collision. |

## How we’ll use this board

- Record the build, commit, and switches with each test result.
- Keep detailed results in the benchmark notes and use this board for priorities and pass criteria.
- For a retail failure, record the disc or build, level, steps to reproduce, and a photo of the full crash screen.

[Claude and Codex handoff](https://github.com/sg2anubis/SeriousSamClassic/blob/dreamcast-handoff/HANDOFF.md)
