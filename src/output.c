/* output.c - formatting of interfaces, routes, lookup results and explanations */
#include "output.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "ip_utils.h"

static const char *ud(int up) { return up ? "UP" : "DOWN"; }
static const char *type_str(route_type_t t) { return t == ROUTE_CONNECTED ? "CONNECTED" : "STATIC"; }

static void fmt_prefix(uint32_t net, uint8_t len, char *out, size_t n)
{
    char ip[IP_STR_LEN];
    ip_to_str(net, ip);
    snprintf(out, n, "%s/%u", ip, len);
}

static void fmt_nexthop(const route_entry_t *r, char *out, size_t n)
{
    if (r->has_next_hop) ip_to_str(r->next_hop_ip, out);
    else snprintf(out, n, "Direct");
}

void output_interfaces(const interface_t *ifs)
{
    printf("%-12s %-6s %-6s %-6s %12s %12s %14s %14s\n",
           "INTERFACE", "ADMIN", "OPER", "STATE", "RX_PACKETS", "TX_PACKETS", "RX_BYTES", "TX_BYTES");
    for (int i = 0; i < 12 + 7 + 7 + 7 + 13 + 13 + 15 + 14; i++) putchar('-');
    putchar('\n');
    if (!ifs) { printf("(no interfaces configured)\n"); return; }
    for (const interface_t *i = ifs; i; i = i->next)
        printf("%-12s %-6s %-6s %-6s %12" PRIu64 " %12" PRIu64 " %14" PRIu64 " %14" PRIu64 "\n",
               i->name, ud(i->admin_up), ud(i->oper_up), ud(if_is_up(i)),
               i->rx_packets, i->tx_packets, i->rx_bytes, i->tx_bytes);
}

void output_routes(const route_entry_t *table, const static_route_t *statics)
{
    char pfx[32], nh[IP_STR_LEN + 8];
    int inactive = 0;

    printf("Active routing table:\n");
    printf("%-20s %-10s %-16s %-10s %s\n", "DESTINATION", "TYPE", "NEXT HOP", "INTERFACE", "PREF");
    for (int i = 0; i < 70; i++) putchar('-');
    putchar('\n');
    if (!table) printf("(routing table is empty)\n");
    for (const route_entry_t *r = table; r; r = r->next) {
        fmt_prefix(r->network_addr, r->prefix_len, pfx, sizeof(pfx));
        fmt_nexthop(r, nh, sizeof(nh));
        printf("%-20s %-10s %-16s %-10s %d\n", pfx, type_str(r->type), nh, r->egress_if, (int)r->preference);
    }

    for (const static_route_t *s = statics; s; s = s->next) if (!s->is_active) inactive++;
    if (inactive) {
        printf("\nInactive configured static routes (excluded from lookups):\n");
        for (const static_route_t *s = statics; s; s = s->next) {
            if (s->is_active) continue;
            fmt_prefix(s->network_addr, s->prefix_len, pfx, sizeof(pfx));
            printf("  %-20s %s\n", pfx, s->inactive_reason);
        }
    }
}

static void print_route_line(const route_entry_t *r)
{
    char pfx[32], nh[IP_STR_LEN + 8];
    fmt_prefix(r->network_addr, r->prefix_len, pfx, sizeof(pfx));
    fmt_nexthop(r, nh, sizeof(nh));
    printf("  %-20s %-10s via %-14s dev %-8s pref %d\n", pfx, type_str(r->type), nh, r->egress_if, (int)r->preference);
}

void output_lookup(uint32_t dst, const lookup_result_t *res)
{
    char d[IP_STR_LEN], pfx[32], nh[IP_STR_LEN + 8];
    ip_to_str(dst, d);
    printf("Destination IP   : %s\n", d);
    if (!res->best) {
        printf("Lookup Result    : NO ROUTE FOUND\n");
        return;
    }
    const route_entry_t *r = res->best;
    fmt_prefix(r->network_addr, r->prefix_len, pfx, sizeof(pfx));
    fmt_nexthop(r, nh, sizeof(nh));
    printf("Matched Route    : %s\n", pfx);
    printf("Route Type       : %s\n", type_str(r->type));
    printf("Egress Interface : %s\n", r->egress_if);
    printf("Next Hop         : %s\n", nh);
    printf("Lookup Result    : SUCCESS\n");
}

void output_explain(uint32_t dst, const lookup_result_t *res,
                    const interface_t *ifs, const static_route_t *statics)
{
    char d[IP_STR_LEN], pfx[32], nh[IP_STR_LEN + 8];
    (void)ifs;
    ip_to_str(dst, d);
    printf("Destination IP: %s\n\n", d);

    if (!res->best) {
        int shown = 0;
        printf("Result: NO ROUTE FOUND\n\nReason:\n");
        printf("  No active connected or static route matches the destination IP.\n");
        for (const static_route_t *s = statics; s; s = s->next) {
            if (s->is_active) continue;
            if ((dst & prefix_to_mask(s->prefix_len)) != s->network_addr) continue;
            if (!shown) { printf("\nConfigured static routes that cover this destination but are INACTIVE:\n"); shown = 1; }
            fmt_prefix(s->network_addr, s->prefix_len, pfx, sizeof(pfx));
            printf("  %-20s %s\n", pfx, s->inactive_reason);
        }
        return;
    }

    printf("Matching routes (%zu):\n", res->match_count);
    for (size_t i = 0; i < res->match_count; i++) print_route_line(res->matches[i]);

    const route_entry_t *r = res->best;
    fmt_prefix(r->network_addr, r->prefix_len, pfx, sizeof(pfx));
    fmt_nexthop(r, nh, sizeof(nh));
    printf("\nSelected route:\n");
    printf("  Prefix:     %s\n", pfx);
    printf("  Type:       %s\n", type_str(r->type));
    printf("  Interface:  %s\n", r->egress_if);
    printf("  Next hop:   %s\n", nh);
    printf("  Preference: %d\n", (int)r->preference);

    printf("\nReason:\n");
    if (res->match_count == 1) {
        printf("  Only one active route matched the destination.\n");
    } else {
        printf("  %zu active routes matched the destination.\n", res->match_count);
        if (res->same_len_count == 1) {
            printf("  The /%u route has the longest prefix, so it wins (longest prefix match).\n", r->prefix_len);
        } else {
            printf("  %zu routes share the longest prefix length /%u.\n", res->same_len_count, r->prefix_len);
            if (res->unresolved_tie)
                printf("  Their preference values are also equal (%d); the route listed first in the table is used.\n", (int)r->preference);
            else
                printf("  Tie broken by preference: lowest value (%d) wins.\n", (int)r->preference);
        }
    }
    printf("\nLookup Result: SUCCESS\n");
}
