# Karnak filename duplication

A stock 16 MiB Flycast snapshot at the start of Karnak matched all 5,399 live filename buffers tagged by the trace at `CTFileName::operator=`. The compact projection build used the same world and assets as the temple-memory replay. This sample was captured before the weapon route so that cold weapon loads and later combat did not affect the census. The allocation trace reported zero lost events.

| Measure | Observed |
| --- | ---: |
| Live filename copies | 5,399 |
| Unique byte-for-byte filenames | 2,291 |
| Duplicate copies beyond the first | 3,108 |
| Current string payload including NUL terminators | 200,942 B |
| Payload with one copy per unique filename | 91,286 B |
| Duplicate payload | 109,656 B |
| Observed allocated chunk bytes | 244,824 B |
| Estimated one-copy chunk bytes with the same allocator size classes | 108,456 B |

The payload difference is 54.6% of this allocation group. The chunk estimate treats every distinct string as its own allocation. A real shared pool would carry its own lookup and lifetime bookkeeping, so its net saving depends on implementation.

The active-world census matched 2,435 of the buffers directly to reflected filename properties. These were the nine entity classes with direct pointer matches. The remaining 2,964 buffers stay unassigned because the snapshot could not tie their pointers directly to an entity filename property.

| Direct owning class | Filename copies | Payload |
| --- | ---: | ---: |
| ModelHolder2 | 2,314 | 80,943 B |
| Switch | 32 | 1,187 B |
| SoundHolder | 31 | 890 B |
| Light | 21 | 630 B |
| MessageHolder | 15 | 1,049 B |
| MusicChanger | 13 | 411 B |
| VoiceHolder | 5 | 187 B |
| MusicHolder | 3 | 95 B |
| MessageItem | 1 | 57 B |

ModelHolder2 accounts for 95% of directly attributed copies. The object allocations for the class remain separate from the filename payload in this table.
