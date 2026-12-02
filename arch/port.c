#include "port.h"

#define SYST_CTRL   (*(volatile uint32_t *)0xE000E010)
#define SYST_LOAD   (*(volatile uint32_t *)0xE000E014)
#define SYST_VAL    (*(volatile uint32_t *)0xE000E018)
#define SCB_ICSR    (*(volatile uint32_t *)0xE000ED04)
#define SCB_SHPR3   (*(volatile uint32_t *)0xE000ED20)  /* PendSV [23:16], SysTick [31:24] */

#define ICSR_PENDSVSET (1u << 28)

/* A task function must never return. If it does, we trap here. */
static void task_return_trap(void) { for (;;) ; }

/*
 * Build a fake stack so the first "return from interrupt" starts the task.
 * Layout, from LOW to HIGH address (what PendSV expects):
 *   R4..R11            <- saved by software (PendSV)
 *   R0 R1 R2 R3 R12 LR PC xPSR   <- popped by hardware on exception return
 */
uint32_t *port_init_stack(uint32_t *top, void (*fn)(void))
{
    top = (uint32_t *)((uint32_t)top & ~7u);          /* 8-byte alignment */

    *(--top) = 0x01000000u;                           /* xPSR: Thumb bit set */
    *(--top) = ((uint32_t)fn) & ~1u;                  /* PC: task entry */
    *(--top) = (uint32_t)task_return_trap;            /* LR */
    for (int i = 0; i < 5; i++) *(--top) = 0;         /* R12, R3, R2, R1, R0 */
    for (int i = 0; i < 8; i++) *(--top) = 0;         /* R11 .. R4 */
    return top;                                       /* saved into tcb->sp */
}

void port_init_hw(void)
{
    /* PendSV = lowest priority, SysTick slightly higher */
    SCB_SHPR3 |= (0xFFu << 16) | (0x80u << 24);

    SYST_LOAD = (CPU_HZ / TICK_HZ) - 1;
    SYST_VAL  = 0;
    SYST_CTRL = 7;   /* enable | interrupt | core clock */
}

void port_yield(void)
{
    SCB_ICSR = ICSR_PENDSVSET;
    __asm volatile ("dsb\n isb");
}

/* critical section */

uint32_t port_enter_critical(void)
{
    uint32_t prev;
    __asm volatile ("mrs %0, primask\n\tcpsid i" : "=r"(prev) :: "memory");
    return prev;
}

void port_exit_critical(uint32_t prev)
{
    __asm volatile ("msr primask, %0" :: "r"(prev) : "memory");
}