#ifndef LIST_H
#define LIST_H
#include <stddef.h>

/* FROZEN: do not change this file without telling the whole team.
 *
 * Intrusive singly-linked FIFO list. NO malloc: a node lives inside the
 * struct that uses it (for example inside a task control block). */
typedef struct node {
  struct node *next;
} node_t;

typedef struct {
  node_t *head;
  node_t *tail;
} list_t;

void list_init(list_t *l);                 /* empty list */
int list_is_empty(const list_t *l);        /* 1 if empty, else 0 */
void list_push_back(list_t *l, node_t *n); /* add at the end */
node_t *list_pop_front(list_t *l);         /* remove first, NULL if empty */
int list_remove(list_t *l,
                node_t *n); /* remove n from anywhere; 1 if found, else 0 */
#endif