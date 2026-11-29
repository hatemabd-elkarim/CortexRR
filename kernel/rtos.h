#ifndef RTOS_H
#define RTOS_H
#include <stdint.h>

void     os_init(void);
int      task_create(void (*fn)(void), uint32_t *stack, uint32_t words);
void     os_start(void);          /* never returns */
void     os_yield(void);
uint32_t os_tick_count(void);
#endif
