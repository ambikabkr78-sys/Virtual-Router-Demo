/* output.h - all human readable formatting */
#ifndef OUTPUT_H
#define OUTPUT_H

#include <stdint.h>
#include "interface.h"
#include "route.h"
#include "routing_engine.h"

void output_interfaces(const interface_t *ifs);
void output_routes(const route_entry_t *table, const static_route_t *statics);
void output_lookup(uint32_t dst, const lookup_result_t *res);
void output_explain(uint32_t dst, const lookup_result_t *res,
                    const interface_t *ifs, const static_route_t *statics);

#endif
