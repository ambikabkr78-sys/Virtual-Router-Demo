/* routing_engine.h - Longest Prefix Match over the active routing table */
#ifndef ROUTING_ENGINE_H
#define ROUTING_ENGINE_H

#include <stddef.h>
#include <stdint.h>
#include "route.h"

typedef struct {
    const route_entry_t **matches;  /* all matching active routes, table order */
    size_t match_count;
    const route_entry_t *best;      /* NULL => no route */
    size_t same_len_count;          /* matches sharing best->prefix_len */
    int    pref_decided;            /* 1 if preference broke an equal-prefix tie */
    int    unresolved_tie;          /* 1 if prefix AND preference tied (first wins) */
} lookup_result_t;

/* Returns 0 on success (best may be NULL), -1 on allocation failure. */
int  route_lookup(const route_entry_t *table, uint32_t dst_host, lookup_result_t *res);
void lookup_result_free(lookup_result_t *res);

#endif
