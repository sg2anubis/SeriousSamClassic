# Stock 16 MiB Flycast campaign

Single-player Normal, started through New Game. The run uses the README's campaign DCOPTS block and the 80-polygon model policy. Optional Karnak switches were outside that block. The fifteen level files and Dreamcast controls matched the base disc files byte for byte.

Both runs booted the CDI below with Flycast's standard 16 MiB RAM configuration. The continuous campaign kept the same session through each real exit and used the literal `please god` console command. The separate Karnak test starts directly on Normal. `gam_iPrecachePolicy = 0` was set in the startup script. The base archive used `--projectile-v4 --metropolis-assets --tomb-fire02 --karnak-assets`, and the supplemental archive used `--metropolis-assets`.

Headroom measures the distance between the highest observed gameplay heap break and the KallistiOS heap boundary at `0x8cff0000`. It excludes the 64 KiB reserved above that boundary. Free blocks inside the heap are additional and can be fragmented. A normal world transition verifies the preceding level's exit. The gameplay location is the sampled player position at the corresponding high-water mark. Entry time includes the load and briefing.

## Disc manifest

```text
Commit a1acb8a1a9f31b3a8e9eb90046428c1659932842
Release, DC_PROFILE=OFF, DC_GAME_STACK_KIB=48, compact segmented GLdc
DCOPTS.TXT
nomodelpreload
smallglimmediate
uploadonlyshadows
compactrainmaps
compactnetricsa
lowrammodelmips=80
smallgllists
lazyeffectframes
streamaica
streamtexframes
shareglblocks
shadowmaskspu
coldmodelspu
streamopaque
8532c258b3d06ca166e03659f08003bff6db59c83d85e0d38954313c41e9b35d campaign-readme-a1acb8a-stock.elf
8939f49d32f60d869a685af3d522980095db47b48e0a7962fbc251ec23d72151 campaign-readme-a1acb8a-stock.cdi
e87b551641a5f18bc8e65a7e42209715f2ce18d014f58eee3bb15421a5a1c9e2 1_00c.gro
08734f6b99e357ba7ce2f8e1aecc6e5494c3382afdd1ed4d955144fecab69702 SE1_10b.gro
8e8c1904fc5742c7e6e917a978db3a4e2dc5bf490e19bda412eff7cfaf3df192 Game_startup.ini
839cd02c7a3217fd3775f26184028da61292d87a52a5e94c6287f20478b0ca39 Dreamcast.ctl
```

## Campaign with `please god`

| Level | Result | Lowest gameplay headroom | Where |
| --- | --- | ---: | --- |
| Hatshepsut | Completed | 4,632 KiB | 423.6 s after entry, x -0.1, y 34.0, z -446.2 |
| Sand Canyon | Completed | 3,460 KiB | 955.1 s after entry, x -107.1, y -14.0, z 22.8 |
| Tomb of Ramses | Completed | 1,508 KiB | 1339.7 s after entry, x 150.1, y 62.0, z -404.9 |
| Valley of the Kings | Failed | — | — |
| Moon Mountains | Unreached | — | — |
| Oasis | Unreached | — | — |
| Dunes | Unreached | — | — |
| Suburbs | Unreached | — | — |
| Sewers | Unreached | — | — |
| Metropolis | Unreached | — | — |
| Alley of the Sphinxes | Unreached | — | — |
| Karnak | Unreached | — | — |
| Luxor | Unreached | — | — |
| Sacred Yards | Unreached | — | — |
| The Great Pyramid | Unreached | — | — |

### Crash log

```text
Out of memory. Requested sbrk_base 0x8cff0000, was 0x8cfef000, diff 4096
SSDC: OUT OF MEMORY: new of 1 KB (1024 bytes) by 8c1a3ca6
```

[Campaign crash log](flycast-stock-normal-campaign-a1acb8a-crash.log)

Valley of the Kings failed at 60% of **preparing world**, before the first playable frame. The 1,024-byte allocation came from `CWorld::AddEntityToCollisionGrid`. The heap break had reached `0x8cfef000`, leaving 4 KiB below the KallistiOS boundary. KallistiOS rejected the following 4 KiB extension to that boundary.

Transition cleanup released 1,233,552 B of live allocations before loading Valley. The used model stock still held 53 entries totaling 1,591,129 B immediately after cleanup.

## Karnak with `please god` and `please giveall`

| Level | Result | Lowest gameplay headroom | Where |
| --- | --- | ---: | --- |
| Karnak | Failed | 8 KiB | 75.5 s after entry, x 732.4, y 2.0, z 2048.0 |

### Crash log

```text
Out of memory. Requested sbrk_base 0x8cff6000, was 0x8cfee000, diff 32768
```

[Karnak crash log](flycast-stock-normal-karnak-a1acb8a-crash.log)

The console confirmed `god: ON` and `giveall: ON`. The player had the minigun equipped and 500 bullets, 100 shells and 50 rockets immediately after the cheat. After moving and firing the minigun, the player equipped the rocket launcher and fired while advancing along the opening corridor. The last sampled position was x 720.0, y 2.0, z 2048.0. The failure was 50.2 seconds after the console commands were submitted. KallistiOS denied a 32 KiB heap extension with 8 KiB left below its boundary. The serial log names late rocket sounds near the failure. It does not identify the exact failed allocation.

### Follow-up with the existing flat-shadow option

After the locked-disc tests finished, a separate disc enabled only the optional `karnakflatshadows` switch. It used the same executable and archive recipe. The option released 949,984 B of live heap, baking eligible static shadows. CDI SHA-256 `d1bee1ea5213a9951e0ec7a7d1a86c1135fb6f87c74fa2df7a538fde2bccca4d`.

With both cheats active, it passed the previous rocket crash point with 684 KiB of observed corridor headroom, up from 8 KiB. The run reached x 671.0 and fired the grenade launcher with 584 KiB remaining. The follow-up ended after the opening corridor check.

## Follow-up on transition memory

A separate build released GLdc's unused polygon blocks and per-draw scratch buffer between scenes as the next world opened. The Hatshepsut → Sand Canyon exit reclaimed 279,352 B of live heap (272.8 KiB). At that checkpoint the opaque/punch-through/translucent list capacities fell from 32/16/168 KiB to 16/8/32 KiB. The draw scratch fell from 112 KiB to zero. CDI SHA-256 `0c5e2838182a4d2ee99891febdb70a0f065c4ff81239962fda968b24484194ff`.

Sand Canyon loaded in the same session. Controller input moved the player 14.4 m after the briefing. The Tomb of Ramses → Valley of the Kings failure still needs a matched retest.
