/* route.h - configured static routes and the active routing table entries */
#ifndef ROUTE_H
#define ROUTE_H

#include <stdint.h>
#include "interface.h"

#define STATIC_PREFERENCE_DEFAULT 100 /* used when "preference" is absent */
#define CONNECTED_PREFERENCE      0
#define REASON_LEN                128

typedef enum { ROUTE_CONNECTED = 0, ROUTE_STATIC = 1 } route_type_t;

/* Entry of the ACTIVE routing table (singly linked list). */
typedef struct route_entry {
    uint32_t     network_addr;   /* masked, host order */
    uint8_t      prefix_len;
    route_type_t type;
    int          has_next_hop;
    uint32_t     next_hop_ip;    /* valid when has_next_hop */
    char         egress_if[IF_NAME_LEN];
    int32_t      preference;     /* lower wins on equal prefix length */
    int          is_active;      /* always 1 for entries in the active table */
    struct route_entry *next;
} route_entry_t;

/* CONFIGURED static route (kept even when it is not usable). */
typedef struct static_route {
    uint32_t network_addr;       /* masked, host order */
    uint8_t  prefix_len;
    int      has_next_hop;
    uint32_t next_hop_ip;
    int      has_egress;
    char     egress_if[IF_NAME_LEN];  /* configured egress interface */
    int32_t  preference;
    int      is_active;          /* result of the last validation */
    char     resolved_if[IF_NAME_LEN];
    char     inactive_reason[REASON_LEN];
    struct static_route *next;
} static_route_t;

void static_routes_free(static_route_t *head);

#endif
