/* cli.h - command line parsing */
#ifndef CLI_H
#define CLI_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef enum {
    CMD_NONE = 0,
    CMD_SHOW_INTERFACES,
    CMD_SHOW_ROUTES,
    CMD_LOOKUP,
    CMD_EXPLAIN_LOOKUP,
    CMD_REPLAY_EVENTS,   /* bonus - not implemented in the baseline */
    CMD_HELP
} command_t;

typedef struct {
    command_t   cmd;
    const char *input_dir;   /* points into argv or to the default */
    char        dest_str[64];
    uint32_t    dest_ip;     /* host order, valid for lookup commands */
} cli_request_t;

#define CLI_DEFAULT_INPUT_DIR "./sample"

/* Returns 0 on success; -1 on a usage error (message written to err). */
int  cli_parse(int argc, char **argv, cli_request_t *req, char *err, size_t errlen);
void cli_print_usage(const char *prog, FILE *stream);

#endif
