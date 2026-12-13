/* config_parser.c - load interfaces.json and static_routes.json with cJSON */
#include "config_parser.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "ip_utils.h"

#define MAX_FILE_SIZE (4L * 1024 * 1024)

static void seterr(char *err, size_t n, const char *fmt, const char *a, const char *b)
{
    snprintf(err, n, fmt, a ? a : "", b ? b : "");
}

/* Read a whole file into a malloc'd NUL-terminated buffer. */
static char *read_file(const char *path, char *err, size_t errlen)
{
    FILE *f = fopen(path, "rb");
    if (!f) { seterr(err, errlen, "cannot open '%s' (file missing or unreadable)", path, NULL); return NULL; }
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); seterr(err, errlen, "cannot read '%s'", path, NULL); return NULL; }
    long sz = ftell(f);
    if (sz < 0 || sz > MAX_FILE_SIZE) { fclose(f); seterr(err, errlen, "'%s' is too large or unreadable", path, NULL); return NULL; }
    rewind(f);
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); seterr(err, errlen, "out of memory reading '%s'", path, NULL); return NULL; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (got != (size_t)sz) { free(buf); seterr(err, errlen, "short read on '%s'", path, NULL); return NULL; }
    buf[sz] = '\0';
    return buf;
}

/* Load + parse; returns root array or NULL (err filled). */
static cJSON *load_json_array(const char *dir, const char *file, char *path, size_t pathlen,
                              char *err, size_t errlen)
{
    snprintf(path, pathlen, "%s/%s", dir, file);
    char *text = read_file(path, err, errlen);
    if (!text) return NULL;
    cJSON *root = cJSON_Parse(text);
    if (!root) {
        const char *p = cJSON_GetErrorPtr();
        size_t off = p ? (size_t)(p - text) : 0;
        snprintf(err, errlen, "malformed JSON in '%s' near byte offset %zu", path, off);
        free(text);
        return NULL;
    }
    free(text);
    if (!cJSON_IsArray(root)) {
        snprintf(err, errlen, "'%s': top-level JSON value must be an array", path);
        cJSON_Delete(root);
        return NULL;
    }
    return root;
}

/* "up"/"down", case-insensitive. Returns 1, 0, or -1 if invalid. */
static int parse_state(const char *s)
{
    char buf[8];
    size_t n = strlen(s);
    if (n == 0 || n >= sizeof(buf)) return -1;
    for (size_t i = 0; i <= n; i++) buf[i] = (char)tolower((unsigned char)s[i]);
    if (strcmp(buf, "up") == 0) return 1;
    if (strcmp(buf, "down") == 0) return 0;
    return -1;
}

/* Optional non-negative integer counter. Returns 0 ok, -1 invalid. */
static int get_counter(const cJSON *obj, const char *key, uint64_t *out)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
    *out = 0;
    if (!it) return 0;
    if (!cJSON_IsNumber(it) || it->valuedouble < 0 || it->valuedouble > 9007199254740992.0 ||
        it->valuedouble != (double)(uint64_t)it->valuedouble)
        return -1;
    *out = (uint64_t)it->valuedouble;
    return 0;
}

int config_load_interfaces(const char *dir, interface_t **head, char *err, size_t errlen)
{
    char path[1024];
    int idx = 0;
    *head = NULL;

    cJSON *root = load_json_array(dir, "interfaces.json", path, sizeof(path), err, errlen);
    if (!root) return -1;

    const cJSON *el;
    cJSON_ArrayForEach(el, root) {
        char where[64];
        snprintf(where, sizeof(where), "interfaces.json entry #%d", idx++);
        if (!cJSON_IsObject(el)) { snprintf(err, errlen, "%s: must be an object", where); goto fail; }

        const cJSON *name = cJSON_GetObjectItemCaseSensitive(el, "name");
        const cJSON *ipp  = cJSON_GetObjectItemCaseSensitive(el, "ip_prefix");
        const cJSON *adm  = cJSON_GetObjectItemCaseSensitive(el, "admin_state");
        const cJSON *opr  = cJSON_GetObjectItemCaseSensitive(el, "oper_state");

        if (!cJSON_IsString(name) || !name->valuestring[0]) { snprintf(err, errlen, "%s: missing or invalid string field 'name'", where); goto fail; }
        if (strlen(name->valuestring) >= IF_NAME_LEN) { snprintf(err, errlen, "%s: interface name too long (max %d)", where, IF_NAME_LEN - 1); goto fail; }
        if (!cJSON_IsString(ipp)) { snprintf(err, errlen, "%s ('%s'): missing or invalid string field 'ip_prefix'", where, name->valuestring); goto fail; }
        if (!cJSON_IsString(adm)) { snprintf(err, errlen, "%s ('%s'): missing or invalid string field 'admin_state'", where, name->valuestring); goto fail; }
        if (!cJSON_IsString(opr)) { snprintf(err, errlen, "%s ('%s'): missing or invalid string field 'oper_state'", where, name->valuestring); goto fail; }

        interface_t *itf = (interface_t *)calloc(1, sizeof(*itf));
        if (!itf) { snprintf(err, errlen, "out of memory"); goto fail; }
        snprintf(itf->name, sizeof(itf->name), "%s", name->valuestring);

        if (cidr_parse(ipp->valuestring, &itf->ip_addr, &itf->prefix_len) != 0) {
            snprintf(err, errlen, "interface '%s': invalid ip_prefix '%s' (expected a.b.c.d/0-32)", itf->name, ipp->valuestring);
            free(itf); goto fail;
        }
        int a = parse_state(adm->valuestring), o = parse_state(opr->valuestring);
        if (a < 0) { snprintf(err, errlen, "interface '%s': admin_state must be 'up' or 'down'", itf->name); free(itf); goto fail; }
        if (o < 0) { snprintf(err, errlen, "interface '%s': oper_state must be 'up' or 'down'", itf->name); free(itf); goto fail; }
        itf->admin_up = a;
        itf->oper_up = o;

        if (get_counter(el, "rx_packets", &itf->rx_packets) || get_counter(el, "tx_packets", &itf->tx_packets) ||
            get_counter(el, "rx_bytes", &itf->rx_bytes) || get_counter(el, "tx_bytes", &itf->tx_bytes)) {
            snprintf(err, errlen, "interface '%s': counters must be non-negative integers", itf->name);
            free(itf); goto fail;
        }
        if (if_add(head, itf) != 0) {
            snprintf(err, errlen, "duplicate interface name '%s'", itf->name);
            free(itf); goto fail;
        }
    }
    cJSON_Delete(root);
    return 0;

fail:
    cJSON_Delete(root);
    if_free_all(*head);
    *head = NULL;
    return -1;
}

int config_load_static_routes(const char *dir, static_route_t **head, char *err, size_t errlen)
{
    char path[1024];
    int idx = 0;
    static_route_t **tail = head;
    *head = NULL;

    cJSON *root = load_json_array(dir, "static_routes.json", path, sizeof(path), err, errlen);
    if (!root) return -1;

    const cJSON *el;
    cJSON_ArrayForEach(el, root) {
        char where[64];
        snprintf(where, sizeof(where), "static_routes.json entry #%d", idx++);
        if (!cJSON_IsObject(el)) { snprintf(err, errlen, "%s: must be an object", where); goto fail; }

        const cJSON *pfx = cJSON_GetObjectItemCaseSensitive(el, "prefix");
        const cJSON *nh  = cJSON_GetObjectItemCaseSensitive(el, "next_hop_ip");
        const cJSON *eg  = cJSON_GetObjectItemCaseSensitive(el, "egress_interface");
        const cJSON *pr  = cJSON_GetObjectItemCaseSensitive(el, "preference");

        if (!cJSON_IsString(pfx)) { snprintf(err, errlen, "%s: missing or invalid string field 'prefix'", where); goto fail; }
        if (nh && !cJSON_IsString(nh)) { snprintf(err, errlen, "%s ('%s'): 'next_hop_ip' must be a string", where, pfx->valuestring); goto fail; }
        if (eg && !cJSON_IsString(eg)) { snprintf(err, errlen, "%s ('%s'): 'egress_interface' must be a string", where, pfx->valuestring); goto fail; }
        if (!nh && !eg) { snprintf(err, errlen, "%s ('%s'): needs 'next_hop_ip' or 'egress_interface'", where, pfx->valuestring); goto fail; }
        if (pr && (!cJSON_IsNumber(pr) || pr->valuedouble != (double)(long)pr->valuedouble ||
                   pr->valuedouble < 0 || pr->valuedouble > 2147483647.0)) {
            snprintf(err, errlen, "%s ('%s'): 'preference' must be a non-negative integer", where, pfx->valuestring);
            goto fail;
        }

        static_route_t *s = (static_route_t *)calloc(1, sizeof(*s));
        if (!s) { snprintf(err, errlen, "out of memory"); goto fail; }
        uint32_t ip;
        if (cidr_parse(pfx->valuestring, &ip, &s->prefix_len) != 0) {
            snprintf(err, errlen, "%s: invalid prefix '%s' (expected a.b.c.d/0-32)", where, pfx->valuestring);
            free(s); goto fail;
        }
        s->network_addr = ip & prefix_to_mask(s->prefix_len);
        if (s->network_addr != ip) {
            char a[IP_STR_LEN], b[IP_STR_LEN];
            ip_to_str(ip, a); ip_to_str(s->network_addr, b);
            fprintf(stderr, "warning: %s: prefix %s/%u has host bits set, using %s/%u\n",
                    where, a, s->prefix_len, b, s->prefix_len);
        }
        if (nh) {
            if (ip_parse(nh->valuestring, &s->next_hop_ip) != 0) {
                snprintf(err, errlen, "%s ('%s'): invalid next_hop_ip '%s'", where, pfx->valuestring, nh->valuestring);
                free(s); goto fail;
            }
            s->has_next_hop = 1;
        }
        if (eg) {
            if (!eg->valuestring[0] || strlen(eg->valuestring) >= IF_NAME_LEN) {
                snprintf(err, errlen, "%s ('%s'): invalid egress_interface name", where, pfx->valuestring);
                free(s); goto fail;
            }
            snprintf(s->egress_if, sizeof(s->egress_if), "%s", eg->valuestring);
            s->has_egress = 1;
        }
        s->preference = pr ? (int32_t)pr->valuedouble : STATIC_PREFERENCE_DEFAULT;
        *tail = s;
        tail = &s->next;
    }
    cJSON_Delete(root);
    return 0;

fail:
    cJSON_Delete(root);
    static_routes_free(*head);
    *head = NULL;
    return -1;
}
