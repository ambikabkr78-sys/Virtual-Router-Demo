/* interface_manager.c - interface list ownership and queries */
#include "interface.h"

#include <stdlib.h>
#include <string.h>

int if_add(interface_t **head, interface_t *node)
{
    interface_t **pp = head;
    while (*pp) {
        if (strcmp((*pp)->name, node->name) == 0) return -1;
        pp = &(*pp)->next;
    }
    node->next = NULL;
    *pp = node;
    return 0;
}

interface_t *if_find(const interface_t *head, const char *name)
{
    for (const interface_t *i = head; i; i = i->next)
        if (strcmp(i->name, name) == 0) return (interface_t *)i;
    return NULL;
}

int if_is_up(const interface_t *itf)
{
    return itf && itf->admin_up && itf->oper_up;
}

size_t if_count(const interface_t *head)
{
    size_t n = 0;
    for (; head; head = head->next) n++;
    return n;
}

void if_free_all(interface_t *head)
{
    while (head) {
        interface_t *n = head->next;
        free(head);
        head = n;
    }
}
