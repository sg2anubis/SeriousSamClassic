# Karnak FPSCR trial on stock 16 MiB

The retail v2 movement capture showed a good saved R8 after `SetDesiredTranslation`, then `0x7f61b1e6` at the `ActiveActions` exit. The same bits represent `+3E38f`, the engine's `UpperLimit(float)` sentinel. FPSCR was `0x0000007c`, with DN clear.

## Compiled delay slots

I inspected the prepared b652plus Disc B ELF and the v2 diagnostic ELF. The table includes trapping arithmetic candidates in the post-translation `ActiveActions` region and the selected named helpers for view rotation, movement sounds and animation. It excludes register transfers such as `fmov` and initialization such as `fldi1`. It is a bounded static scan, with no claim of reachability for every branch or coverage of indirect callees. `Rotate_HPB`, `RoundViewAngle` and `AnimatePlayer` have inlined paths in this build.

| SH-4 branch and slot | Disc B / v2 branch address | Code after the slot and write risk |
| --- | --- | --- |
| `Vector<float,3>::Length`, `jmp @r1` to `sqrtf`, `fmac fr0,fr0,fr5` | `8c0356c0` / `8c035730` | Two literal-pool halfwords precede `CAnyProjection3D::CAnyProjection3D`. If control reaches the constructor, its `AABBox<float,2>::SetToNormalizedEmpty` call writes the exact sentinel through the inherited `r4`. The pool must be crossed first and one halfword is not decoded as a valid instruction by objdump. |
| `Vector<float,3>::ManhattanNorm`, `rts`, `fadd fr1,fr0` | `8c0a6c6a` / `8c0a6f36` | Falls into `Matrix<float,3,3>::GetColumn`. It reads through inherited `r4` and writes a three-word result through inherited `r2`. There is no direct `r15` store in the fall-through routine and its destination has not been linked to the crash slot. |
| `CAnimObject::GetAnimLength`, `rts`, `fmul fr1,fr0` | `8c039ac2` / `8c039b32` | Falls into another `rts` with `fldi1 fr0`. That path returns `1.0f` with no intervening stack or argument-pointer store. |

The post-translation `ActiveActions` body itself had no matching arithmetic slots. The selected `SetDesiredRotation`, `SetDesiredTranslation`, rotation matrix and vector multiply routines, `PlaySound` overloads, `BodyStillAnimation`, `StartModelAnim`, `SendEvent`, `SpawnReminder`, `SetRandomMouthPitch`, `CSoundObject::Stop` and `__movmemSI12_i4` also had none. The arithmetic inputs to watch are near-zero view or local velocity components and their intermediate squares or sums. No denormal operand was captured on hardware.

One `Length` call in the inlined animation branch is particularly relevant. At `8c139638` on Disc B and `8c139904` on v2, it receives the local vector at `SP+60`. `Length` advances `r4` eight bytes to the final component. The adjacent projection constructor passes `r4+84` to its empty-box initializer. That gives `SP+60+8+84 = SP+152`, exactly where `ActiveActions` saved R8. The first two box words are `+3E38f` and the next two are `-3E38f`. This is an exact address and value match conditional on reaching that constructor. It does not prove how execution got there. The raw hardware FPU trap PC and adjacent instructions are still the deciding evidence.

## Fixed-mode Flycast run

Relinked the trial executable with the FPSCR source changes against the existing Disc B build inputs. Kept the prepared Disc B game files and options. Readback of the resulting image matched all 201 file paths from the v2 diagnostic and found differences only in `1ST_READ.BIN`. The v3 stack probes were excluded from the executable.

- Stock 16 MiB Flycast, fresh boot, Custom Level Karnak on Normal. Startup logged `FPSCR 00000000 -> 00040000 (main thread 00040000)`.
- The emulator driver temporarily limited weapon availability to the three requested guns so controller presses could select them consecutively. All three were already present. It observed equipped IDs **6 → 9 → 8** (Tommy Gun → Grenade Launcher → Rocket Launcher), restored the real inventory mask, then completed 160 vblanks of forward input with the rocket launcher still equipped.
- FPU traps and slot trap counters were both **0** at the end. There was no guest exception. The fixed mode passed the requested replay. There was no matched legacy-mode run or forced denormal trap test in this check. The emulator result leaves the retail cause and fix unconfirmed.
- Local logs are in `work/flycast-runs/fpscr-karnak-stock16`. The retail trial is `D:/DCprojects/disk/Troubleshooting/hardware-b652-fpscr.cdi`, 380,979,476 bytes, SHA-256 `a038e739d36e66c35e1b6ba7bc3beea28504cad25b70609e7d651162b861612e`. The matching ELF is in `work/dc-discs`.

## Fixed versus legacy mode and Stop Game

A later pair used two fresh stock 16 MiB Flycast runs. Readback matched all 201 files except `DCOPTS.TXT`, where the legacy arm added `kosfpscr`. The executable and game data were identical. Both replays used the same three-weapon selection fixture, restored inventory before moving, then opened the pause menu and confirmed Stop Game after movement.

| Mode | Game-thread FPSCR at startup | Gun sequence and forward movement | FPU traps / slot traps | Stop Game |
| --- | --- | --- | --- | --- |
| Fixed | `00000000 → 00040000` | Completed, IDs 6 → 9 → 8 | 0 / 0 | Returned to main menu and logged 278,528 B of renderer scratch released |
| Legacy (`kosfpscr`) | `00000000 → 00000000` | Completed, IDs 6 → 9 → 8 | 0 / 0 | Returned to main menu and logged 278,528 B of renderer scratch released |

The old-mode switch worked and reproduced the zero starting FPSCR. These ordinary emulator runs did not exercise a denormal trap or reproduce either hardware crash. This leaves the existing fixed-mode retail CDI as the next hardware test. The legacy CDI is local for comparison and does not need to be burned. Logs are in `work/flycast-runs/fpscr-ab-fixed-stock16` and `work/flycast-runs/fpscr-ab-legacy-stock16`.
