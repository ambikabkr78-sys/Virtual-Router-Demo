/*
 * cJSON.h - minimal cJSON-compatible JSON parser (read-only subset).
 *
 * This file exposes the SAME names/types as Dave Gamble's cJSON for the subset
 * used by this project, so the upstream cJSON.c / cJSON.h can be dropped over
 * include/cJSON.h and src/cJSON.c without touching any other source file.
 * Implemented: cJSON_Parse, cJSON_Delete, cJSON_GetErrorPtr,
 * cJSON_GetObjectItemCaseSensitive, cJSON_Is{Array,Object,String,Number,Bool},
 * cJSON_ArrayForEach, cJSON_GetArraySize.
 */
#ifndef CJSON_H
#define CJSON_H

#ifdef __cplusplus
extern "C" {
#endif

#define cJSON_Invalid (0)
#define cJSON_False   (1 << 0)
#define cJSON_True    (1 << 1)
#define cJSON_NULL    (1 << 2)
#define cJSON_Number  (1 << 3)
#define cJSON_String  (1 << 4)
#define cJSON_Array   (1 << 5)
#define cJSON_Object  (1 << 6)

typedef struct cJSON {
    struct cJSON *next;
    struct cJSON *prev;
    struct cJSON *child;
    int    type;
    char  *valuestring;
    int    valueint;
    double valuedouble;
    char  *string;      /* key name when the item is an object member */
} cJSON;

typedef int cJSON_bool;

cJSON      *cJSON_Parse(const char *value);
void        cJSON_Delete(cJSON *item);
const char *cJSON_GetErrorPtr(void);
cJSON      *cJSON_GetObjectItemCaseSensitive(const cJSON *object, const char *string);
int         cJSON_GetArraySize(const cJSON *array);
cJSON_bool  cJSON_IsArray(const cJSON *item);
cJSON_bool  cJSON_IsObject(const cJSON *item);
cJSON_bool  cJSON_IsString(const cJSON *item);
cJSON_bool  cJSON_IsNumber(const cJSON *item);
cJSON_bool  cJSON_IsBool(const cJSON *item);

#define cJSON_ArrayForEach(element, array) \
    for ((element) = ((array) != NULL) ? (array)->child : NULL; (element) != NULL; (element) = (element)->next)

#ifdef __cplusplus
}
#endif
#endif
