    .syntax unified
    .cpu cortex-m3
    .thumb

    .global PendSV_Handler
    .global port_start
    .extern current_tcb
    .extern scheduler_next

/* ---- Context switch: runs when PendSV fires ---- */
    .thumb_func
    .type PendSV_Handler, %function
PendSV_Handler:
    cpsid   i
    mrs     r0, psp                 /* task's stack pointer */
    stmdb   r0!, {r4-r11}           /* save R4-R11 (hardware already saved the rest) */
    ldr     r1, =current_tcb
    ldr     r2, [r1]
    str     r0, [r2]                /* current_tcb->sp = r0 */

    push    {r3, lr}                /* keep EXC_RETURN; r3 pads to 8-byte alignment */
    bl      scheduler_next          /* C: updates current_tcb */
    pop     {r3, lr}

    ldr     r1, =current_tcb
    ldr     r2, [r1]
    ldr     r0, [r2]                /* new task's saved sp */
    ldmia   r0!, {r4-r11}           /* restore R4-R11 */
    msr     psp, r0
    cpsie   i
    bx      lr                      /* hardware restores the rest, new task runs */

/* ---- Launch the very first task ---- */
    .thumb_func
    .type port_start, %function
port_start:
    ldr     r0, =0xE000ED08         /* VTOR */
    ldr     r0, [r0]
    ldr     r0, [r0]                /* word 0 of vector table = initial MSP */
    msr     msp, r0                 /* reset main stack */

    ldr     r0, =current_tcb
    ldr     r1, [r0]
    ldr     r0, [r1]                /* first task's saved sp */
    ldmia   r0!, {r4-r11}           /* skip the R4-R11 area */
    msr     psp, r0
    movs    r1, #2
    msr     control, r1             /* thread mode now uses PSP */
    isb

    pop     {r0-r3}                 /* hardware-frame registers, by hand */
    pop     {r12}
    pop     {lr}
    pop     {r1}                    /* PC = task entry */
    pop     {r2}                    /* xPSR, discarded */
    cpsie   i
    orr     r1, r1, #1              /* set Thumb bit */
    bx      r1
    .end
