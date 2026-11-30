#ifndef PORT_H
#define PORT_H
#include <stdint.h>

#define CPU_HZ   25000000u   /* mps2-an385 system clock */
#define TICK_HZ  1000u       /* 1 ms tick */

uint32_t *port_init_stack(uint32_t *stack_top, void (*fn)(void));
void port_init_hw(void);     /* interrupt priorities + SysTick */
void port_yield(void);       /* request a context switch (sets PendSV pending) */
void port_start(void);       /* launch first task, never returns (asm) */
uint32_t port_enter_critical(void);        /* turns interrupts off, returns the OLD state */
void     port_exit_critical(uint32_t prev); /* puts the OLD state back */
#endif
