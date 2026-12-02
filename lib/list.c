#include "list.h"

void list_init(list_t *l) {
    l->head = l->tail = NULL;
}

int list_is_empty(const list_t *l) {
    return (l->head == NULL) ? 1 : 0;
}

void list_push_back(list_t *l, node_t *n) {
    n->next = NULL;
    if (list_is_empty(l)) {
        l->head = l->tail = n;
    } else {
        l->tail->next = n;
        l->tail = n;
    }
}

node_t *list_pop_front(list_t *l) {
    if (list_is_empty(l)) {
        return NULL;
    }
    node_t *front = l->head;
    l->head = front->next;
    if (l->head == NULL) {     
        l->tail = NULL;
    }
    front->next = NULL;
    return front;
}

int list_remove(list_t *l, node_t *n) {
    node_t *prev = NULL;
    node_t *cur = l->head;

    while (cur != NULL) {
        if (cur == n) {
            if (prev == NULL) {        
                l->head = cur->next;
            } else {                    
                prev->next = cur->next;
            }
            if (cur == l->tail) {       
                l->tail = prev;        
            }
            cur->next = NULL;
            return 1;
        }
        prev = cur;
        cur = cur->next;
    }
    return 0;                           /* not in list */
}