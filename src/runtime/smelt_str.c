#include "smelt_str.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

smelt_str smelt_str_copy_n(const char* s, size_t n) {
    smelt_str out;
    out.data = (char*)malloc(n + 1);
    if (!out.data) {
        out.len = 0;
        return out;
    }
    if (n > 0 && s) {
        memcpy(out.data, s, n);
    }
    out.data[n] = '\0';
    out.len = n;
    return out;
}

smelt_str smelt_str_from_cstr(const char* s) {
    if (!s) {
        return smelt_str_copy_n("", 0);
    }
    return smelt_str_copy_n(s, strlen(s));
}

void smelt_str_free(smelt_str* s) {
    if (!s) {
        return;
    }
    free(s->data);
    s->data = 0;
    s->len = 0;
}

int smelt_str_contains_cstr(const smelt_str* s, const char* needle) {
    if (!s || !s->data || !needle) {
        return 0;
    }
    return strstr(s->data, needle) != 0 ? 1 : 0;
}

smelt_str smelt_str_upper(const smelt_str* s) {
    size_t i;
    smelt_str out;
    if (!s || !s->data) {
        return smelt_str_copy_n("", 0);
    }
    out = smelt_str_copy_n(s->data, s->len);
    for (i = 0; i < out.len; ++i) {
        out.data[i] = (char)toupper((unsigned char)out.data[i]);
    }
    return out;
}

smelt_str smelt_str_lower(const smelt_str* s) {
    size_t i;
    smelt_str out;
    if (!s || !s->data) {
        return smelt_str_copy_n("", 0);
    }
    out = smelt_str_copy_n(s->data, s->len);
    for (i = 0; i < out.len; ++i) {
        out.data[i] = (char)tolower((unsigned char)out.data[i]);
    }
    return out;
}
