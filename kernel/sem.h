#ifndef SEM_H
#define SEM_H
#include "list.h"

/* Counting semaphore. */
typedef struct {
  int count;      /* available units */
  list_t waiters; /* tasks blocked on this semaphore, FIFO */
} sem_t;

void sem_init(sem_t *s, int count);
void sem_wait(sem_t *s); /* blocks if count == 0 */
void sem_post(sem_t *s); /* wakes the first waiter, or count++ */
#endif