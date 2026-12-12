# Karnak small-block pool sizing on stock 16 MiB

The census replays the allocation trace from the temple minigun failure through frame 5742, VBlank 46,380. The largest free heap chunk at that point was 30,728 B. See [the failure report](karnak-temple-minigun-fragmentation.md) for the ELF, route and heap ceiling. Pool sizes below are based on requested bytes. The 51,409 requests under consideration occupied 1,773,240 B of validated allocator chunks in the same snapshot.

## Live requests by class

Birth refers to the previously recorded creation of the physical pointer. An in-place resize retains its birth time. An address reused after a free is a new allocation. Load spans the Karnak load marker at VBlank 2,033 up to the first gameplay frame at VBlank 12,781. Given this boundary, assets loaded during or after the later opening briefing count as gameplay. The trace had zero lost records through the snapshot.

| Request size | Live blocks | Payload B | Before load | During load | During play |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1–8 B | 4,279 | 23,344 | 977 | 2,995 | 307 |
| 9–16 B | 14,781 | 207,829 | 2,515 | 11,893 | 373 |
| 17–24 B | 9,415 | 199,739 | 1,472 | 7,740 | 203 |
| 25–32 B | 8,501 | 260,749 | 1,621 | 6,791 | 89 |
| 33–40 B | 4,241 | 157,422 | 1,681 | 2,388 | 172 |
| 41–48 B | 3,901 | 181,085 | 1,107 | 2,387 | 407 |
| 49–56 B | 2,839 | 148,184 | 325 | 1,974 | 540 |
| 57–64 B | 3,452 | 209,113 | 87 | 3,307 | 58 |
| **All** | **51,409** | **1,387,465** | **9,785** | **39,475** | **2,149** |

**76.8%** of the surviving requests were born during load, **19.0%** before load, and **4.2%** during gameplay. The 9–32 B classes hold 32,697 blocks, or 63.6% of the census.

## Thirty seconds of combat churn

VBlanks 41,829–43,629 at 60 VBlanks per second. This window includes the repeated firing bursts recorded in the temple route. Rates are per emulated second. The slot columns count each traced result and old-pointer removal except for in-place reallocations. Direct counts restrict each column to a trace event with no old pointer or no replacement pointer, respectively. These are trace semantics. The allocator can implement a realloc internally in several ways. The small classes showed both class changes and in-place resizes, so both views matter for the pool API.

| Request size | Slot births/s | Slot removals/s | Direct allocations/s | Direct frees/s |
| --- | ---: | ---: | ---: | ---: |
| 1–8 B | 241.7 | 241.7 | 241.7 | 241.7 |
| 9–16 B | 30.4 | 66.3 | 30.3 | 66.2 |
| 17–24 B | 45.7 | 49.4 | 45.7 | 49.4 |
| 25–32 B | 10.8 | 10.8 | 10.8 | 10.8 |
| 33–40 B | 45.2 | 45.0 | 45.2 | 45.0 |
| 41–48 B | 10.4 | 10.5 | 10.4 | 10.5 |
| 49–56 B | 37.8 | 37.8 | 37.8 | 37.8 |
| 57–64 B | 0.9 | 0.9 | 0.9 | 0.9 |

There were zero unmatched old pointers in this combat window. The 9–16 B class had 1,095 in-place realloc results during the 30 seconds. Most came from sizes outside the same class, so holding an existing slot for a same-class resize and moving only when the requested capacity requires it should be measured separately. The smallest class accounted for over half of counted slot births, despite holding only 8.3% of the surviving small blocks.

## Page capacity comparison

Rounding each live request up to its 8 B size class would occupy **1,505,520 B of slots** before page bookkeeping. The following is a static packing calculation per class with 32 B reserved per page and current live counts rounded up to full pages. It assumes dense occupancy, 8 B-aligned slots, an in-slot freelist, no additional bitmap and no extra alignment charge in the underlying page allocation.

| Page size | Dense footprint at checkpoint |
| --- | ---: |
| 1 KiB | 1,587,200 B |
| 2 KiB | 1,540,096 B |
| 4 KiB | 1,536,000 B |

The 2 and 4 KiB figures differ by only 4 KiB at this snapshot. Start the comparison with **4 KiB pages and eight size classes**, and compare 2 KiB if sparsely occupied pages remain after Stop Game or level transitions. The dense 4 KiB estimate is 237,240 B below current validated chunks. The live heap uses 8 B alignment for the measured stock allocator payloads. Any pool must preserve the caller contract for allocations requiring stricter alignment. Measure actual page creation, pages released, and largest free chunk at the minigun switch before judging savings. The existing weapons and heap code were left alone for this measurement.
