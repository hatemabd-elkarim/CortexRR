#ifndef TASK_H
#define TASK_H

#include "list.h"
#include <stddef.h>
#include <stdint.h>

typedef enum {
  TASK_READY = 0,
  TASK_RUNNING,
  TASK_SLEEPING,
  TASK_BLOCKED
} task_state_t;

typedef struct tcb {
  uint32_t *sp;
  node_t node;
  uint32_t wake_tick;
  task_state_t state;
} tcb_t;

_Static_assert(offsetof(tcb_t, sp) == 0, "sp must be the first field of tcb_t");

extern tcb_t *volatile current_tcb;

#define TCB_FROM_NODE(n) ((tcb_t *)((char *)(n) - offsetof(tcb_t, node)))

tcb_t *task_current(void);
void scheduler_next(void);

void task_delay(uint32_t ticks);
void task_block_current(void);
void task_unblock(tcb_t *task);

/* Helpers used when the caller already disabled interrupts */
void task_block_current_locked(void);
int task_unblock_locked(tcb_t *task);

/* helpers for sem.c and mutex.c */
void task_block_on_locked(
    list_t *line); /* current task joins the line and blocks */
tcb_t *task_wake_first_locked(
    list_t *line); /* first waiter -> READY, returns it or NULL */

#endif
