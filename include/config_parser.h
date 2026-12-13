/* config_parser.h - JSON configuration loading (cJSON) */
#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H

#include <stddef.h>
#include "interface.h"
#include "route.h"

/* Both return 0 on success. On failure they return -1, write a human readable
 * message into err (errlen bytes) and leave *head == NULL (no partial state). */
int config_load_interfaces(const char *dir, interface_t **head, char *err, size_t errlen);
int config_load_static_routes(const char *dir, static_route_t **head, char *err, size_t errlen);

#endif
