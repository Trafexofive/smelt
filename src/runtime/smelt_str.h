#ifndef SMELT_RUNTIME_STR_H
#define SMELT_RUNTIME_STR_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char* data;
    size_t len;
} smelt_str;

smelt_str smelt_str_from_cstr(const char* s);
smelt_str smelt_str_copy_n(const char* s, size_t n);
void smelt_str_free(smelt_str* s);
int smelt_str_contains_cstr(const smelt_str* s, const char* needle);
smelt_str smelt_str_upper(const smelt_str* s);
smelt_str smelt_str_lower(const smelt_str* s);

#ifdef __cplusplus
}
#endif

#endif
