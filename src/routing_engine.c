/* routing_engine.c - Longest Prefix Match with preference tie-break */
#include "routing_engine.h"

#include <stdlib.h>

#include "ip_utils.h"

int route_lookup(const route_entry_t *table, uint32_t dst, lookup_result_t *res)
{
    size_t n = 0, k = 0;
    const route_entry_t *best = NULL;

    res->matches = NULL;
    res->match_count = 0;
    res->best = NULL;
    res->same_len_count = 0;
    res->pref_decided = 0;
    res->unresolved_tie = 0;

    for (const route_entry_t *r = table; r; r = r->next)
        if (r->is_active && (dst & prefix_to_mask(r->prefix_len)) == r->network_addr) n++;
    if (n == 0) return 0;

    res->matches = (const route_entry_t **)malloc(n * sizeof(*res->matches));
    if (!res->matches) return -1;

    for (const route_entry_t *r = table; r; r = r->next) {
        if (!r->is_active || (dst & prefix_to_mask(r->prefix_len)) != r->network_addr) continue;
        res->matches[k++] = r;
        /* longer prefix wins; on equal prefix the lower preference wins;
         * on full tie the earlier table entry is kept (strict < / >) */
        if (!best || r->prefix_len > best->prefix_len ||
            (r->prefix_len == best->prefix_len && r->preference < best->preference))
            best = r;
    }
    res->match_count = k;
    res->best = best;

    for (size_t i = 0; i < k; i++) {
        const route_entry_t *m = res->matches[i];
        if (m->prefix_len != best->prefix_len) continue;
        res->same_len_count++;
        if (m != best && m->preference > best->preference) res->pref_decided = 1;
        if (m != best && m->preference == best->preference) res->unresolved_tie = 1;
    }
    return 0;
}

void lookup_result_free(lookup_result_t *res)
{
    free(res->matches);
    res->matches = NULL;
    res->match_count = 0;
    res->best = NULL;
}
