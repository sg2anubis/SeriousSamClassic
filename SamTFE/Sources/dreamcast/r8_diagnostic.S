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

    .balign 4
.Ltrace:
    .long _DCR8Trace
    .global _DCR8EntryResume
_DCR8EntryResume:
    .long 0
    .global _DCR8MoveTarget
_DCR8MoveTarget:
    .long 0
