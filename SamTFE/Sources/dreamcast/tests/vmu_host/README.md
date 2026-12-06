# VMU host test

Builds `Engine/Base/Dreamcast/DCVmu.cpp` on a PC (Linux or WSL) with stand-in
KallistiOS maple/vmufs/timer calls (`stub/`), and checks the VMU screens,
beeper, events, pause screen, the non-blocking maple sends and the save files.
The stand-in maple queue behaves like KOS 2.2.2: frames stay UNSENT until a
"vblank" sends them, and the "DMA end" answers every sent frame.

    cd SamTFE/Sources/dreamcast/tests/vmu_host
    g++ -std=gnu++17 -g -O0 -fsanitize=address,undefined -w -DFIRST_ENCOUNTER \
        -Istub -I../../.. vmu_host_test.cpp -lz -o vmu_host_test
    ./vmu_host_test        # ends with "ALL OK"; screens.txt has every screen as ASCII art

It doesn't cover Player.es, Headman.es, Game.cpp or SeriousSam.cpp (they need
Ecc and the engine). For a compile check of DCVmu.cpp against the real KOS
2.2.2 headers without DreamSDK: `sh4-linux-gnu-g++ -fsyntax-only -nostdinc
-Uunix -U__unix__ -U__linux__ -D_arch_dreamcast -D_arch_sub_pristine
-DPLATFORM_UNIX=1 -DPLATFORM_DREAMCAST=1 -DFIRST_ENCOUNTER -Wcast-align=strict`
with KOS's `include` and `kernel/arch/dreamcast/include`, newlib's
`libc/include` (and a small `newlib.h`), GCC's own include dir and
`SamTFE/Sources` on the include path.
