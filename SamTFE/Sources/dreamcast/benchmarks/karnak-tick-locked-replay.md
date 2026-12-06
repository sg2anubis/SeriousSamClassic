# Karnak tick-locked replay control

## Method

The isolated SH-4 diagnostic captures each decoded single-player `CPlayerAction` immediately before the authoritative tick calls `CPlayerTarget::ApplyActionPacket`. Each record carries the game-stream sequence. After restoring the same checkpoint, the other two arms replace the input with the recorded packet at that same sequence. A replay rejects a missing or misnumbered action. It captures the existing extensive synchronization CRC after the tick has finished applying actions, processing events, thinking and moving.

All arms ran in 16 MiB Flycast using the earlier Karnak collision scene. The middle arm adds a five-microsecond wait per brush collision call. `reusebrushclip` is off in all arms. Each packet is 48 bytes. The tape, sequence list and CRC list use 40,320 bytes total in this diagnostic build. No CDI was built.

## Results

| Arm | Completed authoritative ticks | Tape errors | CRC differences vs capture |
| --- | ---: | ---: | ---: |
| Record, delay off | 720 | 0 | — |
| Replay, 5 µs delay | 720 | 0 | 0 |
| Replay, delay off | 720 | 0 | 0 |

All three covered sequences 646–1365. The first CRC was `d88b4338` and the last was `6f80cc4a`. The earlier video-frame-driven control detected divergence with the same timing change. This tick-locked test passed the timing-only gate. Collision optimization parity and retail performance remain separate tests.

## Reproduction artifacts

In the isolated workspace, `work/build-karnak-tick-replay-r2.py` rebuilds the test executable, `work/start-karnak-tick-replay-r2.py` stages the emulator fixture and records all arms, and `work/report-karnak-tick-replay.py` compares all 720 checksums strictly. The logs are under `work/flycast-runs/karnak-tick-replay-r2-probed-16`.
