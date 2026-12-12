# Dreamcast ZIP crash screen diagnostic

The retail Sand Canyon photo cut off the reason for a ZIP failure while spawning the large health pickup. The Dreamcast crash display keeps 48 columns of the fatal detail. The diagnostic patch moves the numeric zlib result and failed operation to the beginning of that detail. The full archive path, member, zlib error name, and message remain in the diagnostic string. The desktop error format is unchanged.

## Matched 16 MiB Flycast test

Both runs used the same SH-4 executable (local commit `9afa534`) and the same emulator-only Sand Canyon fixture. The fixture shifts the authored reward touch field to the straight approach path. The original trigger and pickup Copier handle the spawn. The two images differed only in one test byte of the health sound: the damaged arm changes the first DEFLATE block type to the reserved value. The original CDI and archive were untouched.

| Arm | Result |
| --- | --- |
| Original archive | All requested sound reads succeeded. The player crossed the trigger and progressed to the end of the 22-second gameplay window. |
| Deliberately invalid block | The game stopped at the intended spawn. The guest log recorded `HealthLarge.wav`, `Error reading from ZIP` and `Z_DATA_ERROR`. |

I inspected the captured 640×480 screen. The detail begins with `ZIP -3: Error reading from ZIP` on row 2, with the numeric code and operation fully readable. The long path follows on that row and remains available in the full diagnostic string.

This validates the diagnostic path. It does not identify which zlib result occurred on retail. No CDI was built.
