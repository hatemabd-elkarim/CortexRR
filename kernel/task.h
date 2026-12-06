#ifndef TASK_H
#define TASK_H

#include <stdint.h>

typedef enum {
    TASK_READY = 0,
    TASK_RUNNING,
    TASK_SLEEPING,
    TASK_BLOCKED
} task_state_t;

typedef struct tcb {
    uint32_t    *sp;
    node_t       node;
    uint32_t     wake_tick;
    task_state_t state;
} tcb_t;

extern tcb_t *volatile current_tcb;

tcb_t *task_current(void);
void scheduler_next(void);
void task_delay(uint32_t ticks);

#endif
