/* router.h - top level context and exit codes */
#ifndef ROUTER_H
#define ROUTER_H

#include "interface.h"
#include "route.h"

#define EXIT_OK     0
#define EXIT_ERROR  1  /* config / runtime error */
#define EXIT_USAGE  2  /* bad command line */
#define EXIT_NOTIMPL 3 /* bonus command not implemented */

typedef struct {
    interface_t   *interfaces;   /* from interfaces.json */
    static_route_t *statics;     /* configured static routes */
    route_entry_t *table;        /* active routing table */
} router_ctx_t;

#endif
