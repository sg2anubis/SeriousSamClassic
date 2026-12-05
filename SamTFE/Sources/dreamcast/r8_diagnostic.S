/* Hooks for the version-checked ActiveActions diagnostic ELF patch.
   Preserve the original player stack layout and normal SH-4 call ABI. */
    .text
    .balign 4
    .global _DCR8Entry
_DCR8Entry:
    mov.l   r8,@-r15
    mov.l   .Ltrace,r2
    mov.l   r8,@r2
    mov.l   r15,@(4,r2)
    mov.l   @r15,r3
    mov.l   r3,@(8,r2)
    mov     #0,r3
    mov.l   r3,@(12,r2)
    mov.l   r3,@(16,r2)
    mov.l   r3,@(20,r2)
    mov.l   r3,@(32,r2)
    mov.l   r3,@(36,r2)
    mov.l   r3,@(40,r2)
    mov     #1,r3
    mov.l   r3,@(24,r2)
    mov.l   r9,@-r15
    mov.l   r10,@-r15
    mov.l   r11,@-r15
    mov.l   r12,@-r15
    mov.l   r13,@-r15
    mov.l   _DCR8EntryResume,r0
    jmp     @r0
     nop

    .balign 4
    .global _DCR8Exit
_DCR8Exit:
    mov.l   .Ltrace,r1
    mov.l   @(44,r15),r2
    mov.l   r2,@(20,r1)
    mov.l   @(24,r1),r2
    add     #4,r2
    mov.l   r2,@(24,r1)
    add     #44,r1
    mov.l   @(32,r15),r2
    mov.l   r2,@r1
    mov.l   @(36,r15),r2
    mov.l   r2,@(4,r1)
    mov.l   @(40,r15),r2
    mov.l   r2,@(8,r1)
    mov.l   @(48,r15),r2
    mov.l   r2,@(12,r1)
    mov.l   @(52,r15),r2
    mov.l   r2,@(16,r1)
    mov.l   @(56,r15),r2
    mov.l   r2,@(20,r1)
    lds.l   @r15+,pr
    fmov    @r15+,fr15
    fmov    @r15+,fr14
    fmov    @r15+,fr13
    fmov    @r15+,fr12
    mov.l   @r15+,r14
    mov.l   @r15+,r13
    mov.l   @r15+,r12
    mov.l   @r15+,r11
    mov.l   @r15+,r10
    mov.l   @r15+,r9
    rts
     mov.l  @r15+,r8

    .balign 4
    .global _DCR8Move
_DCR8Move:
    mov.l   .Ltrace,r2
    sts     pr,r3
    mov.l   r3,@(28,r2)
    mov.l   @(4,r2),r3
    mov.l   @r3,r3
    mov.l   r3,@(12,r2)
    mov     #2,r3
    mov.l   r3,@(24,r2)
    mov.l   _DCR8MoveTarget,r1
    jsr     @r1
     nop
    mov.l   .Ltrace,r2
    mov.l   @(4,r2),r3
    mov.l   @r3,r3
    mov.l   r3,@(16,r2)
    mov     #3,r3
    mov.l   r3,@(24,r2)
    mov.l   @(28,r2),r3
    lds     r3,pr
    rts
     nop

/* The nearby bridge has pushed r0. The two interior checkpoints replay
   their original instructions. PR is reloaded from the regular frame at exit. */
    .balign 4
    .global _DCR8Checkpoint
_DCR8Checkpoint:
    mov.l   r1,@-r15
    mov.l   r2,@-r15
    movt    r2
    mov.l   r2,@-r15
    sts     pr,r0
    mov.l   _DCR8SoundReturn,r1
    cmp/eq  r1,r0
    mov.l   .Ltrace,r1  /* PC-relative loads cannot occupy an SH-4 delay slot. */
    bf      .Lanimation
    mov.l   @(4,r1),r0
    mov.l   @r0,r0
    mov.l   r0,@(32,r1)
    mov     #1,r0
    mov.l   r0,@(40,r1)
    mov.l   @r15+,r2
    shlr    r2
    mov.l   @r15+,r2
    mov.l   @r15+,r1
    mov.l   @r15+,r0
    mov.l   @(16,r9),r2
    rts
     mov    #1,r1

.Lanimation:
    mov.l   @(4,r1),r0
    mov.l   @r0,r0
    mov.l   r0,@(36,r1)
    mov.l   @(40,r1),r0
    or      #2,r0
    mov.l   r0,@(40,r1)
    mov.l   @r15+,r2
    shlr    r2
    mov.l   @r15+,r2
    mov.l   @r15+,r1
    mov.l   @r15+,r0
    mov.l   @r3,r8
    rts
     add    r8,r11

    .balign 4
.Ltrace:
    .long _DCR8Trace
    .global _DCR8EntryResume
_DCR8EntryResume:
    .long 0
    .global _DCR8MoveTarget
_DCR8MoveTarget:
    .long 0
    .global _DCR8SoundReturn
_DCR8SoundReturn:
    .long 0
