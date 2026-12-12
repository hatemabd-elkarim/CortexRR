#ifndef MUTEX_H
#define MUTEX_H
#include "list.h"

struct tcb;

/* Mutex with owner tracking. Kernel owner implements it in kernel/mutex.c (Week
 * 3). */
typedef struct {
  struct tcb *owner; /* NULL when free */
  list_t waiters;    /* tasks blocked on this mutex, FIFO */
} mutex_t;

void mutex_init(mutex_t *m);
void mutex_lock(mutex_t *m);   /* blocks if held by another task */
void mutex_unlock(mutex_t *m); /* only the owner may unlock */
#endif