/* ip_utils.c - strict IPv4 / CIDR helpers */
#include "ip_utils.h"

#include <arpa/inet.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

int ip_parse(const char *s, uint32_t *out_host)
{
    struct in_addr a;
    if (!s || !out_host) return -1;
    if (inet_pton(AF_INET, s, &a) != 1) return -1;
    *out_host = ntohl(a.s_addr);
    return 0;
}

int cidr_parse(const char *s, uint32_t *out_ip_host, uint8_t *out_len)
{
    char ipbuf[IP_STR_LEN + 1];
    const char *slash;
    size_t n;
    long len = 0;

    if (!s || !out_ip_host || !out_len) return -1;
    slash = strchr(s, '/');
    if (!slash || strchr(slash + 1, '/')) return -1;
    n = (size_t)(slash - s);
    if (n == 0 || n > IP_STR_LEN - 1) return -1;
    memcpy(ipbuf, s, n);
    ipbuf[n] = '\0';

    /* prefix length: 1-2 plain digits only (rejects "", "-1", "+8", " 8", "24x") */
    {
        const char *d = slash + 1;
        size_t dl = strlen(d);
        if (dl == 0 || dl > 2) return -1;
        for (size_t i = 0; i < dl; i++)
            if (!isdigit((unsigned char)d[i])) return -1;
        len = strtol(d, NULL, 10);
        if (len < 0 || len > 32) return -1;
    }
    if (ip_parse(ipbuf, out_ip_host) != 0) return -1;
    *out_len = (uint8_t)len;
    return 0;
}

uint32_t prefix_to_mask(uint8_t len)
{
    if (len == 0) return 0u;
    if (len >= 32) return 0xFFFFFFFFu;
    return 0xFFFFFFFFu << (32 - len);
}

void ip_to_str(uint32_t ip_host, char *buf)
{
    struct in_addr a;
    a.s_addr = htonl(ip_host);
    if (!inet_ntop(AF_INET, &a, buf, IP_STR_LEN)) buf[0] = '\0';
}
