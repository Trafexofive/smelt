#include "smelt_str.h"
#include "smelt_gc.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

smelt_str smelt_str_copy_n(const char* s, size_t n) {
    smelt_str out;
    out.data = (char*)malloc(n + 1);
    if (out.data) {
        if (n > 0 && s) {
            memcpy(out.data, s, n);
        }
        out.data[n] = '\0';
        out.len = n;
    } else {
        out.len = 0;
    }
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

char* smelt_str_concat_raw(const char* a, const char* b) {
    if (!a) a = "";
    if (!b) b = "";
    size_t la = strlen(a);
    size_t lb = strlen(b);
    char* ret = (char*)smelt_gc_alloc(la + lb + 1);
    if (ret) {
        memcpy(ret, a, la);
        memcpy(ret + la, b, lb);
        ret[la + lb] = '\0';
    }
    return ret;
}

int smelt_str_eq_raw(const char* a, const char* b) {
    if (a == b) return 1;
    if (!a || !b) return 0;
    return strcmp(a, b) == 0;
}

// TUI string utilities

char* smelt_str_format_int(int val) {
    char* ret = (char*)smelt_gc_alloc(32);
    if (ret) {
        snprintf(ret, 32, "%d", val);
    }
    return ret;
}

char* smelt_str_format_float(double val, int precision) {
    char* ret = (char*)smelt_gc_alloc(64);
    if (ret) {
        snprintf(ret, 64, "%.*f", precision, val);
    }
    return ret;
}

char* smelt_str_repeat(const char* s, int count) {
    if (!s || count <= 0) return smelt_str_concat_raw("", "");
    size_t len = strlen(s);
    size_t total = len * count;
    char* ret = (char*)smelt_gc_alloc(total + 1);
    if (ret) {
        size_t i;
        ret[0] = '\0';
        for (i = 0; i < (size_t)count; i++) {
            memcpy(ret + i * len, s, len);
        }
        ret[total] = '\0';
    }
    return ret;
}

char* smelt_str_pad_left(const char* s, int width, const char* pad_char) {
    if (!s) s = "";
    char pad = (pad_char && pad_char[0]) ? pad_char[0] : ' ';
    int len = (int)strlen(s);
    if (len >= width) return smelt_str_concat_raw(s, "");
    int pad_len = width - len;
    char* ret = (char*)smelt_gc_alloc(width + 1);
    if (ret) {
        int i;
        for (i = 0; i < pad_len; i++) ret[i] = pad;
        memcpy(ret + pad_len, s, len);
        ret[width] = '\0';
    }
    return ret;
}

char* smelt_str_pad_right(const char* s, int width, const char* pad_char) {
    if (!s) s = "";
    char pad = (pad_char && pad_char[0]) ? pad_char[0] : ' ';
    int len = (int)strlen(s);
    if (len >= width) return smelt_str_concat_raw(s, "");
    int pad_len = width - len;
    char* ret = (char*)smelt_gc_alloc(width + 1);
    if (ret) {
        int i;
        memcpy(ret, s, len);
        for (i = 0; i < pad_len; i++) ret[len + i] = pad;
        ret[width] = '\0';
    }
    return ret;
}

char* smelt_str_trim(const char* s) {
    if (!s) return smelt_str_concat_raw("", "");
    while (*s && isspace((unsigned char)*s)) s++;
    if (*s == '\0') return smelt_str_concat_raw("", "");
    const char* end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) end--;
    int len = (int)(end - s + 1);
    char* ret = (char*)smelt_gc_alloc(len + 1);
    if (ret) {
        memcpy(ret, s, len);
        ret[len] = '\0';
    }
    return ret;
}

char* smelt_str_substr(const char* s, int start, int len) {
    if (!s) return smelt_str_concat_raw("", "");
    int slen = (int)strlen(s);
    if (start < 0) start = 0;
    if (start >= slen) return smelt_str_concat_raw("", "");
    if (len < 0 || start + len > slen) len = slen - start;
    char* ret = (char*)smelt_gc_alloc(len + 1);
    if (ret) {
        memcpy(ret, s + start, len);
        ret[len] = '\0';
    }
    return ret;
}

int smelt_str_parse_int(const char* s) {
    if (!s) return 0;
    return atoi(s);
}

double smelt_str_parse_float(const char* s) {
    if (!s) return 0.0;
    return atof(s);
}

char* smelt_str_itoa(int val, char* buf, int buf_size) {
    if (!buf || buf_size <= 0) return 0;
    snprintf(buf, buf_size, "%d", val);
    return buf;
}

int smelt_str_len(const char* s) {
    if (!s) return 0;
    return (int)strlen(s);
}

int smelt_str_char_at(const char* s, int idx) {
    if (!s || idx < 0) return 0;
    int len = (int)strlen(s);
    if (idx >= len) return 0;
    return (unsigned char)s[idx];
}

char* smelt_str_join(const char** parts, int count, const char* sep) {
    if (!parts || count <= 0) return smelt_str_concat_raw("", "");
    if (!sep) sep = "";
    int i;
    size_t total = 0;
    size_t sep_len = strlen(sep);
    for (i = 0; i < count; i++) {
        if (parts[i]) total += strlen(parts[i]);
    }
    if (count > 1) total += sep_len * (count - 1);
    char* ret = (char*)smelt_gc_alloc(total + 1);
    if (ret) {
        size_t pos = 0;
        for (i = 0; i < count; i++) {
            if (i > 0) {
                memcpy(ret + pos, sep, sep_len);
                pos += sep_len;
            }
            if (parts[i]) {
                size_t len = strlen(parts[i]);
                memcpy(ret + pos, parts[i], len);
                pos += len;
            }
        }
        ret[pos] = '\0';
    }
    return ret;
}

// Additional string utilities for instance support

int smelt_str_len_cstr(const char* s) {
    if (!s) return 0;
    return (int)strlen(s);
}

char smelt_str_char_at_cstr(const char* s, int idx) {
    if (!s || idx < 0) return '\0';
    size_t len = strlen(s);
    if ((size_t)idx >= len) return '\0';
    return s[idx];
}

smelt_str smelt_str_substr_cstr(const char* s, int start, int len) {
    smelt_str result;
    result.data = 0;
    result.len = 0;
    if (!s || start < 0 || len <= 0) return result;
    size_t slen = strlen(s);
    if ((size_t)start >= slen) return result;
    if ((size_t)(start + len) > slen) len = (int)(slen - start);
    result.data = (char*)smelt_gc_alloc(len + 1);
    if (result.data) {
        memcpy(result.data, s + start, len);
        result.data[len] = '\0';
        result.len = len;
    }
    return result;
}

int smelt_str_contains_cstr_raw(const char* haystack, const char* needle) {
    if (!haystack || !needle) return 0;
    return strstr(haystack, needle) != 0 ? 1 : 0;
}

char* smelt_str_upper_cstr(const char* s) {
    if (!s) return smelt_str_concat_raw("", "");
    size_t len = strlen(s);
    char* ret = (char*)smelt_gc_alloc(len + 1);
    if (ret) {
        size_t i;
        for (i = 0; i < len; i++) {
            unsigned char c = (unsigned char)s[i];
            if (c >= 'a' && c <= 'z') {
                ret[i] = c - 'a' + 'A';
            } else {
                ret[i] = s[i];
            }
        }
        ret[len] = '\0';
    }
    return ret;
}

char* smelt_str_lower_cstr(const char* s) {
    if (!s) return smelt_str_concat_raw("", "");
    size_t len = strlen(s);
    char* ret = (char*)smelt_gc_alloc(len + 1);
    if (ret) {
        size_t i;
        for (i = 0; i < len; i++) {
            unsigned char c = (unsigned char)s[i];
            if (c >= 'A' && c <= 'Z') {
                ret[i] = c - 'A' + 'a';
            } else {
                ret[i] = s[i];
            }
        }
        ret[len] = '\0';
    }
    return ret;
}
