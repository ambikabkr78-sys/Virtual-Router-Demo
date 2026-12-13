/*
 * cJSON.c - minimal cJSON-compatible JSON parser (see include/cJSON.h).
 * Strict RFC 8259 parsing, recursion depth limited, no writing/printing.
 */
#include "cJSON.h"

#include <stdlib.h>
#include <string.h>

#define MAX_DEPTH 128

static const char *g_error_ptr = NULL;

typedef struct {
    const char *start;
    const char *p;
    int depth;
} ctx_t;

static cJSON *new_item(int type)
{
    cJSON *it = (cJSON *)calloc(1, sizeof(*it));
    if (it) it->type = type;
    return it;
}

static void skip_ws(ctx_t *c)
{
    while (*c->p == ' ' || *c->p == '\t' || *c->p == '\n' || *c->p == '\r') c->p++;
}

static int fail(ctx_t *c)
{
    g_error_ptr = c->p;
    return 0;
}

static int hex4(const char *s, unsigned *out)
{
    unsigned v = 0;
    for (int i = 0; i < 4; i++) {
        char ch = s[i];
        v <<= 4;
        if (ch >= '0' && ch <= '9') v |= (unsigned)(ch - '0');
        else if (ch >= 'a' && ch <= 'f') v |= (unsigned)(ch - 'a' + 10);
        else if (ch >= 'A' && ch <= 'F') v |= (unsigned)(ch - 'A' + 10);
        else return 0;
    }
    *out = v;
    return 1;
}

static int put_utf8(char *dst, unsigned cp)
{
    if (cp < 0x80) { dst[0] = (char)cp; return 1; }
    if (cp < 0x800) { dst[0] = (char)(0xC0 | (cp >> 6)); dst[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
    if (cp < 0x10000) {
        dst[0] = (char)(0xE0 | (cp >> 12)); dst[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        dst[2] = (char)(0x80 | (cp & 0x3F)); return 3;
    }
    dst[0] = (char)(0xF0 | (cp >> 18)); dst[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    dst[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); dst[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

/* Parses a quoted string at c->p; returns malloc'd decoded string or NULL. */
static char *parse_string_raw(ctx_t *c)
{
    if (*c->p != '"') { fail(c); return NULL; }
    const char *q = c->p + 1;
    size_t cap = 1;
    while (*q && *q != '"') { if (*q == '\\' && q[1]) q++; q++; cap++; }
    if (*q != '"') { c->p = q; fail(c); return NULL; }
    cap += 4;
    char *out = (char *)malloc(cap + 8);
    if (!out) { fail(c); return NULL; }
    char *d = out;
    q = c->p + 1;
    while (*q != '"') {
        unsigned char ch = (unsigned char)*q;
        if (ch < 0x20) { c->p = q; fail(c); free(out); return NULL; }
        if (ch != '\\') { *d++ = *q++; continue; }
        q++;
        switch (*q) {
        case '"': *d++ = '"'; break;
        case '\\': *d++ = '\\'; break;
        case '/': *d++ = '/'; break;
        case 'b': *d++ = '\b'; break;
        case 'f': *d++ = '\f'; break;
        case 'n': *d++ = '\n'; break;
        case 'r': *d++ = '\r'; break;
        case 't': *d++ = '\t'; break;
        case 'u': {
            unsigned cp;
            if (!hex4(q + 1, &cp)) { c->p = q; fail(c); free(out); return NULL; }
            q += 4;
            if (cp >= 0xD800 && cp <= 0xDBFF) {
                unsigned lo;
                if (q[1] == '\\' && q[2] == 'u' && hex4(q + 3, &lo) && lo >= 0xDC00 && lo <= 0xDFFF) {
                    cp = 0x10000 + (((cp - 0xD800) << 10) | (lo - 0xDC00));
                    q += 6;
                } else { c->p = q; fail(c); free(out); return NULL; }
            } else if (cp >= 0xDC00 && cp <= 0xDFFF) { c->p = q; fail(c); free(out); return NULL; }
            d += put_utf8(d, cp);
            break;
        }
        default: c->p = q; fail(c); free(out); return NULL;
        }
        q++;
    }
    *d = '\0';
    c->p = q + 1;
    return out;
}

static cJSON *parse_value(ctx_t *c);

static cJSON *parse_number(ctx_t *c)
{
    const char *s = c->p, *q = s;
    if (*q == '-') q++;
    if (*q == '0') q++;
    else if (*q >= '1' && *q <= '9') { while (*q >= '0' && *q <= '9') q++; }
    else { fail(c); return NULL; }
    if (*q == '.') { q++; if (!(*q >= '0' && *q <= '9')) { c->p = q; fail(c); return NULL; } while (*q >= '0' && *q <= '9') q++; }
    if (*q == 'e' || *q == 'E') {
        q++; if (*q == '+' || *q == '-') q++;
        if (!(*q >= '0' && *q <= '9')) { c->p = q; fail(c); return NULL; }
        while (*q >= '0' && *q <= '9') q++;
    }
    char *end;
    double v = strtod(s, &end);
    cJSON *it = new_item(cJSON_Number);
    if (!it) { fail(c); return NULL; }
    it->valuedouble = v;
    it->valueint = v >= 2147483647.0 ? 2147483647 : (v <= -2147483648.0 ? (-2147483647 - 1) : (int)v);
    c->p = q;
    return it;
}

static int append_child(cJSON *parent, cJSON *child)
{
    if (!parent->child) { parent->child = child; return 1; }
    cJSON *t = parent->child;
    while (t->next) t = t->next;
    t->next = child;
    child->prev = t;
    return 1;
}

static cJSON *parse_array(ctx_t *c)
{
    cJSON *arr = new_item(cJSON_Array);
    if (!arr) { fail(c); return NULL; }
    c->p++; /* [ */
    skip_ws(c);
    if (*c->p == ']') { c->p++; return arr; }
    for (;;) {
        skip_ws(c);
        cJSON *v = parse_value(c);
        if (!v) { cJSON_Delete(arr); return NULL; }
        append_child(arr, v);
        skip_ws(c);
        if (*c->p == ',') { c->p++; continue; }
        if (*c->p == ']') { c->p++; return arr; }
        fail(c); cJSON_Delete(arr); return NULL;
    }
}

static cJSON *parse_object(ctx_t *c)
{
    cJSON *obj = new_item(cJSON_Object);
    if (!obj) { fail(c); return NULL; }
    c->p++; /* { */
    skip_ws(c);
    if (*c->p == '}') { c->p++; return obj; }
    for (;;) {
        skip_ws(c);
        char *key = parse_string_raw(c);
        if (!key) { cJSON_Delete(obj); return NULL; }
        skip_ws(c);
        if (*c->p != ':') { fail(c); free(key); cJSON_Delete(obj); return NULL; }
        c->p++;
        skip_ws(c);
        cJSON *v = parse_value(c);
        if (!v) { free(key); cJSON_Delete(obj); return NULL; }
        v->string = key;
        append_child(obj, v);
        skip_ws(c);
        if (*c->p == ',') { c->p++; continue; }
        if (*c->p == '}') { c->p++; return obj; }
        fail(c); cJSON_Delete(obj); return NULL;
    }
}

static cJSON *parse_value(ctx_t *c)
{
    skip_ws(c);
    if (c->depth >= MAX_DEPTH) { fail(c); return NULL; }
    cJSON *it = NULL;
    switch (*c->p) {
    case '"': {
        char *s = parse_string_raw(c);
        if (!s) return NULL;
        it = new_item(cJSON_String);
        if (!it) { free(s); fail(c); return NULL; }
        it->valuestring = s;
        return it;
    }
    case '[': c->depth++; it = parse_array(c); c->depth--; return it;
    case '{': c->depth++; it = parse_object(c); c->depth--; return it;
    case 't': if (strncmp(c->p, "true", 4) == 0) { c->p += 4; it = new_item(cJSON_True); if (it) it->valueint = 1; else fail(c); return it; } break;
    case 'f': if (strncmp(c->p, "false", 5) == 0) { c->p += 5; return new_item(cJSON_False); } break;
    case 'n': if (strncmp(c->p, "null", 4) == 0) { c->p += 4; return new_item(cJSON_NULL); } break;
    default:
        if (*c->p == '-' || (*c->p >= '0' && *c->p <= '9')) return parse_number(c);
    }
    fail(c);
    return NULL;
}

cJSON *cJSON_Parse(const char *value)
{
    g_error_ptr = NULL;
    if (!value) return NULL;
    ctx_t c = { value, value, 0 };
    cJSON *root = parse_value(&c);
    if (!root) return NULL;
    skip_ws(&c);
    if (*c.p != '\0') { /* trailing garbage */
        g_error_ptr = c.p;
        cJSON_Delete(root);
        return NULL;
    }
    return root;
}

void cJSON_Delete(cJSON *item)
{
    while (item) {
        cJSON *next = item->next;
        if (item->child) cJSON_Delete(item->child);
        free(item->valuestring);
        free(item->string);
        free(item);
        item = next;
    }
}

const char *cJSON_GetErrorPtr(void) { return g_error_ptr; }

cJSON *cJSON_GetObjectItemCaseSensitive(const cJSON *object, const char *string)
{
    if (!object || !string || object->type != cJSON_Object) return NULL;
    for (cJSON *c = object->child; c; c = c->next)
        if (c->string && strcmp(c->string, string) == 0) return c;
    return NULL;
}

int cJSON_GetArraySize(const cJSON *array)
{
    int n = 0;
    if (!array) return 0;
    for (cJSON *c = array->child; c; c = c->next) n++;
    return n;
}

cJSON_bool cJSON_IsArray(const cJSON *i)  { return i && i->type == cJSON_Array; }
cJSON_bool cJSON_IsObject(const cJSON *i) { return i && i->type == cJSON_Object; }
cJSON_bool cJSON_IsString(const cJSON *i) { return i && i->type == cJSON_String; }
cJSON_bool cJSON_IsNumber(const cJSON *i) { return i && i->type == cJSON_Number; }
cJSON_bool cJSON_IsBool(const cJSON *i)   { return i && (i->type == cJSON_True || i->type == cJSON_False); }
