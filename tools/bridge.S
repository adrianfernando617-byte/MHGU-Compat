/* Detour trampoline + native call bridge — same ABI as the MHWI IG mod's
 * bridge.S (MIT, MHGURecomp upstream). Trimmed to one detour slot (index 0).
 */
.syntax unified
.arm
.fpu neon
.text
.align 2
/* Layout below the Cpu frame matches the IG mod: Cpu(512), scratch, copied
 * incoming args(256). c->r[13] points at the copied incoming stack args. */
.macro DETOUR name, index
.global \name
.hidden \name
.type \name,%function
\name:
 sub sp,sp,#0x2300
 stmia sp,{r0-r12}
 str lr,[sp,#56]
 add r0,sp,#0x2300
 add r1,sp,#0x2200
 str r1,[sp,#52]
 mov r2,#64
1: ldr r3,[r0],#4
 str r3,[r1],#4
 subs r2,r2,#1
 bne 1b
 add r0,sp,#256
 vstmia r0!,{d0-d15}
 vstmia r0,{d16-d31}
 vmrs r0,fpscr
 str r0,[sp,#92]
 mov r0,sp
 mov r1,#\index
 bl ig_dispatch
 ldr r0,[sp,#92]
 vmsr fpscr,r0
 add r0,sp,#256
 vldmia r0!,{d0-d15}
 vldmia r0,{d16-d31}
 ldr lr,[sp,#56]
 ldmia sp,{r0-r12}
 add sp,sp,#0x2300
 bx lr
.size \name,.-\name
.endm
.hidden ig_dispatch
DETOUR ml_detour_0,0

/* ARM native ABI bridge: forwards saved stack args into a fresh outgoing
 * frame, restores the Cpu's register/VFP/fpscr image around the call. */
.global ml_native_call
.hidden ml_native_call
.type ml_native_call,%function
ml_native_call:
    push {r4-r11,r12,lr}
    vpush {d8-d15}
    sub sp,sp,#256
    mov r4,r0
    mov r5,r1
    ldr r6,[r4,#52]
    mov r7,sp
    mov r8,#64
1:  ldr r0,[r6],#4
    str r0,[r7],#4
    subs r8,r8,#1
    bne 1b
    ldr r0,[r4,#92]
    vmsr fpscr,r0
    add r0,r4,#256
    vldmia r0!,{d0-d15}
    vldmia r0,{d16-d31}
    ldr r12,[r4,#48]
    ldmia r4,{r0-r3}
    blx r5
    stmia r4,{r0-r3}
    str r12,[r4,#48]
    vmrs r0,fpscr
    str r0,[r4,#92]
    add r0,r4,#256
    vstmia r0!,{d0-d15}
    vstmia r0,{d16-d31}
    add sp,sp,#256
    vpop {d8-d15}
    pop {r4-r11,r12,pc}
.size ml_native_call,.-ml_native_call
