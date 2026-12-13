/* route_manager.c - connected routes, static route validation, active table */
#include "route_manager.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ip_utils.h"

void static_routes_free(static_route_t *head)
{
    while (head) {
        static_route_t *n = head->next;
        free(head);
        head = n;
    }
}

size_t route_table_count(const route_entry_t *head)
{
    size_t n = 0;
    for (; head; head = head->next) n++;
    return n;
}

void route_table_free(route_entry_t *head)
{
    while (head) {
        route_entry_t *n = head->next;
        free(head);
        head = n;
    }
}

static route_entry_t **append(route_entry_t **tail, route_entry_t *e)
{
    *tail = e;
    return &e->next;
}

/* Longest-prefix active CONNECTED route containing ip, or NULL. */
static const route_entry_t *resolve_connected(const route_entry_t *table, uint32_t ip)
{
    const route_entry_t *best = NULL;
    for (const route_entry_t *r = table; r; r = r->next) {
        if (r->type != ROUTE_CONNECTED) continue;
        if ((ip & prefix_to_mask(r->prefix_len)) != r->network_addr) continue;
        if (!best || r->prefix_len > best->prefix_len) best = r;
    }
    return best;
}

static void set_reason(static_route_t *s, const char *fmt, const char *a, const char *b)
{
    s->is_active = 0;
    s->resolved_if[0] = '\0';
    snprintf(s->inactive_reason, sizeof(s->inactive_reason), fmt, a, b ? b : "");
}

route_entry_t *route_table_build(const interface_t *ifs, static_route_t *statics, int *oom)
{
    route_entry_t *head = NULL, **tail = &head;
    if (oom) *oom = 0;

    /* 1. connected routes from interfaces that are admin UP and oper UP */
    for (const interface_t *i = ifs; i; i = i->next) {
        if (!if_is_up(i)) continue;
        route_entry_t *e = (route_entry_t *)calloc(1, sizeof(*e));
        if (!e) goto nomem;
        e->network_addr = i->ip_addr & prefix_to_mask(i->prefix_len);
        e->prefix_len = i->prefix_len;
        e->type = ROUTE_CONNECTED;
        e->has_next_hop = 0;
        e->preference = CONNECTED_PREFERENCE;
        e->is_active = 1;
        snprintf(e->egress_if, sizeof(e->egress_if), "%s", i->name);
        tail = append(tail, e);
    }

    /* 2. static routes: validate against the connected routes built above */
    const route_entry_t *connected_view = head; /* statics are appended after, resolve_connected skips them */
    for (static_route_t *s = statics; s; s = s->next) {
        char ipstr[IP_STR_LEN];
        const char *egress = NULL;

        s->is_active = 0;
        s->resolved_if[0] = '\0';
        s->inactive_reason[0] = '\0';

        if (s->has_next_hop) {
            const route_entry_t *via = resolve_connected(connected_view, s->next_hop_ip);
            ip_to_str(s->next_hop_ip, ipstr);
            if (!via) {
                set_reason(s, "next hop %s is not reachable via any active connected route", ipstr, NULL);
                continue;
            }
            if (s->has_egress && strcmp(s->egress_if, via->egress_if) != 0) {
                set_reason(s, "next hop resolves to %s but configured egress is %s", via->egress_if, s->egress_if);
                continue;
            }
            egress = via->egress_if;
        } else {
            const interface_t *itf = if_find(ifs, s->egress_if);
            if (!itf) {
                set_reason(s, "egress interface %s does not exist", s->egress_if, NULL);
                continue;
            }
            if (!if_is_up(itf)) {
                set_reason(s, "egress interface %s is DOWN", s->egress_if, NULL);
                continue;
            }
            egress = itf->name;
        }

        route_entry_t *e = (route_entry_t *)calloc(1, sizeof(*e));
        if (!e) goto nomem;
        e->network_addr = s->network_addr;
        e->prefix_len = s->prefix_len;
        e->type = ROUTE_STATIC;
        e->has_next_hop = s->has_next_hop;
        e->next_hop_ip = s->next_hop_ip;
        e->preference = s->preference;
        e->is_active = 1;
        snprintf(e->egress_if, sizeof(e->egress_if), "%s", egress);
        snprintf(s->resolved_if, sizeof(s->resolved_if), "%s", egress);
        s->is_active = 1;
        tail = append(tail, e);
    }
    return head;

nomem:
    route_table_free(head);
    if (oom) *oom = 1;
    return NULL;
}
