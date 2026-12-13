/* cli.c - parse "router_demo <command> [dest-ip] [--input-dir <path>]" */
#include "cli.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "ip_utils.h"

static void seterr(char *err, size_t n, const char *fmt, const char *a)
{
    snprintf(err, n, fmt, a ? a : "");
}

void cli_print_usage(const char *prog, FILE *stream)
{
    fprintf(stream,
        "Usage: %s <command> [arguments] [--input-dir <dir>]\n"
        "\n"
        "Commands:\n"
        "  show-interfaces            Show interface states and RX/TX counters\n"
        "                             (alias: show-interface-stats)\n"
        "  show-routes                Show the active routing table\n"
        "  lookup <dest-ip>           Longest-prefix-match lookup (concise result)\n"
        "  explain-lookup <dest-ip>   Lookup with candidates and reasoning\n"
        "  replay-events              Bonus: not implemented in this baseline\n"
        "  help                       Show this message\n"
        "\n"
        "Options:\n"
        "  --input-dir <dir>          Directory with interfaces.json and static_routes.json\n"
        "                             (default: %s)\n"
        "\n"
        "Exit codes: 0 ok, 1 config/runtime error, 2 usage error, 3 not implemented\n",
        prog, CLI_DEFAULT_INPUT_DIR);
}

int cli_parse(int argc, char **argv, cli_request_t *req, char *err, size_t errlen)
{
    const char *pos[2];
    int npos = 0;
    struct stat st;

    memset(req, 0, sizeof(*req));
    req->input_dir = CLI_DEFAULT_INPUT_DIR;

    if (argc < 2) { seterr(err, errlen, "no command given", NULL); return -1; }

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "--input-dir") == 0) {
            if (i + 1 >= argc) { seterr(err, errlen, "option --input-dir requires a directory argument", NULL); return -1; }
            req->input_dir = argv[++i];
        } else if (strncmp(a, "--input-dir=", 12) == 0) {
            req->input_dir = a + 12;
        } else if (strcmp(a, "--help") == 0 || strcmp(a, "-h") == 0) {
            req->cmd = CMD_HELP;
            return 0;
        } else if (a[0] == '-' && a[1] == '-') {
            seterr(err, errlen, "unknown option '%s'", a);
            return -1;
        } else if (npos < 2) {
            pos[npos++] = a;
        } else {
            seterr(err, errlen, "unexpected extra argument '%s'", a);
            return -1;
        }
    }
    if (npos == 0) { seterr(err, errlen, "no command given", NULL); return -1; }

    const char *c = pos[0];
    int needs_ip = 0;
    if (strcmp(c, "show-interfaces") == 0 || strcmp(c, "show-interface-stats") == 0) req->cmd = CMD_SHOW_INTERFACES;
    else if (strcmp(c, "show-routes") == 0) req->cmd = CMD_SHOW_ROUTES;
    else if (strcmp(c, "lookup") == 0) { req->cmd = CMD_LOOKUP; needs_ip = 1; }
    else if (strcmp(c, "explain-lookup") == 0) { req->cmd = CMD_EXPLAIN_LOOKUP; needs_ip = 1; }
    else if (strcmp(c, "replay-events") == 0) req->cmd = CMD_REPLAY_EVENTS;
    else if (strcmp(c, "help") == 0) { req->cmd = CMD_HELP; return 0; }
    else { seterr(err, errlen, "unknown command '%s'", c); return -1; }

    if (needs_ip) {
        if (npos < 2) { seterr(err, errlen, "command '%s' requires a destination IPv4 address", c); return -1; }
        if (strlen(pos[1]) >= sizeof(req->dest_str) || ip_parse(pos[1], &req->dest_ip) != 0) {
            seterr(err, errlen, "invalid destination IPv4 address '%s'", pos[1]);
            return -1;
        }
        snprintf(req->dest_str, sizeof(req->dest_str), "%s", pos[1]);
    } else if (npos > 1) {
        seterr(err, errlen, "unexpected extra argument '%s'", pos[1]);
        return -1;
    }

    if (req->cmd != CMD_REPLAY_EVENTS) {
        if (stat(req->input_dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
            seterr(err, errlen, "input directory '%s' does not exist or is not a directory", req->input_dir);
            return -1;
        }
    }
    return 0;
}
