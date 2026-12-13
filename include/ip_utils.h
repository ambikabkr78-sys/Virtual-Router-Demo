/* ip_utils.h - strict IPv4 / CIDR helpers (all values in HOST byte order) */
#ifndef IP_UTILS_H
#define IP_UTILS_H

#include <stdint.h>

#define IP_STR_LEN 16 /* "255.255.255.255" + NUL */

/* Parse dotted-decimal IPv4 (strict, via inet_pton). Returns 0 on success, -1 on error. */
int ip_parse(const char *s, uint32_t *out_host);

/* Parse "a.b.c.d/len". len must be plain digits in [0,32]. Returns 0 / -1. */
int cidr_parse(const char *s, uint32_t *out_ip_host, uint8_t *out_len);

/* /0 -> 0x00000000 (avoids the undefined 32-bit shift), /32 -> 0xFFFFFFFF */
uint32_t prefix_to_mask(uint8_t len);

/* Format host-order address as dotted decimal. buf must hold IP_STR_LEN bytes. */
void ip_to_str(uint32_t ip_host, char *buf);

#endif
