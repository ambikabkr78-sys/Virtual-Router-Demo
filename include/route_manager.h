/* route_manager.h - connected-route derivation, static-route validation, table build */
#ifndef ROUTE_MANAGER_H
#define ROUTE_MANAGER_H

#include "route.h"

/*
 * Build the active routing table:
 *   1. one CONNECTED route per interface that is admin UP and oper UP
 *   2. every configured static route that validates (next hop reachable via an
 *      active connected route, or egress interface exists and is UP)
 * Each static route's is_active / resolved_if / inactive_reason is updated.
 * Returns the list head (may be NULL if the table is empty) or NULL on OOM
 * with *oom set to 1.
 */
route_entry_t *route_table_build(const interface_t *ifs, static_route_t *statics, int *oom);

size_t route_table_count(const route_entry_t *head);
void   route_table_free(route_entry_t *head);

#endif
