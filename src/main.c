/* main.c - entry point: parse CLI, load config, build table, run the command */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cli.h"
#include "config_parser.h"
#include "output.h"
#include "route_manager.h"
#include "router.h"
#include "routing_engine.h"

static void ctx_free(router_ctx_t *c)
{
    route_table_free(c->table);
    static_routes_free(c->statics);
    if_free_all(c->interfaces);
    memset(c, 0, sizeof(*c));
}

int main(int argc, char **argv)
{
    router_ctx_t ctx;
    cli_request_t req;
    char err[512];
    int rc = EXIT_OK;
    const char *prog = (argc > 0 && argv[0]) ? argv[0] : "router_demo";

    memset(&ctx, 0, sizeof(ctx));

    if (cli_parse(argc, argv, &req, err, sizeof(err)) != 0) {
        fprintf(stderr, "error: %s\n\n", err);
        cli_print_usage(prog, stderr);
        return EXIT_USAGE;
    }
    if (req.cmd == CMD_HELP) {
        cli_print_usage(prog, stdout);
        return EXIT_OK;
    }
    if (req.cmd == CMD_REPLAY_EVENTS) {
        fprintf(stderr, "replay-events is a bonus feature and is not implemented in this baseline.\n");
        return EXIT_NOTIMPL;
    }

    /* every command needs the interfaces */
    if (config_load_interfaces(req.input_dir, &ctx.interfaces, err, sizeof(err)) != 0) {
        fprintf(stderr, "error: %s\n", err);
        return EXIT_ERROR;
    }

    if (req.cmd == CMD_SHOW_INTERFACES) {
        output_interfaces(ctx.interfaces);
        ctx_free(&ctx);
        return EXIT_OK;
    }

    /* routing commands: static routes + active table */
    if (config_load_static_routes(req.input_dir, &ctx.statics, err, sizeof(err)) != 0) {
        fprintf(stderr, "error: %s\n", err);
        ctx_free(&ctx);
        return EXIT_ERROR;
    }
    int oom = 0;
    ctx.table = route_table_build(ctx.interfaces, ctx.statics, &oom);
    if (oom) {
        fprintf(stderr, "error: out of memory while building the routing table\n");
        ctx_free(&ctx);
        return EXIT_ERROR;
    }

    if (req.cmd == CMD_SHOW_ROUTES) {
        output_routes(ctx.table, ctx.statics);
    } else { /* lookup / explain-lookup share one LPM implementation */
        lookup_result_t res;
        if (route_lookup(ctx.table, req.dest_ip, &res) != 0) {
            fprintf(stderr, "error: out of memory during lookup\n");
            rc = EXIT_ERROR;
        } else {
            if (req.cmd == CMD_LOOKUP) output_lookup(req.dest_ip, &res);
            else output_explain(req.dest_ip, &res, ctx.interfaces, ctx.statics);
            lookup_result_free(&res);
        }
    }
    ctx_free(&ctx);
    return rc;
}
