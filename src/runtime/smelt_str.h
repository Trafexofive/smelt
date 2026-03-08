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

// smelt_str operations
smelt_str smelt_str_from_cstr(const char* s);
smelt_str smelt_str_copy_n(const char* s, size_t n);
void smelt_str_free(smelt_str* s);
int smelt_str_contains_cstr(const smelt_str* s, const char* needle);
smelt_str smelt_str_upper(const smelt_str* s);
smelt_str smelt_str_lower(const smelt_str* s);
int smelt_str_len_cstr(const char* s);
char smelt_str_char_at_cstr(const char* s, int idx);
smelt_str smelt_str_substr_cstr(const char* s, int start, int len);
int smelt_str_contains_cstr_raw(const char* haystack, const char* needle);
char* smelt_str_upper_cstr(const char* s);
char* smelt_str_lower_cstr(const char* s);

// Raw C string operations (for primitives)
char* smelt_str_concat_raw(const char* a, const char* b);
int smelt_str_eq_raw(const char* a, const char* b);

// TUI string utilities
char* smelt_str_format_int(int val);
char* smelt_str_format_float(double val, int precision);
char* smelt_str_repeat(const char* s, int count);
char* smelt_str_pad_left(const char* s, int width, const char* pad_char);
char* smelt_str_pad_right(const char* s, int width, const char* pad_char);
char* smelt_str_trim(const char* s);
char* smelt_str_substr(const char* s, int start, int len);
int smelt_str_parse_int(const char* s);
double smelt_str_parse_float(const char* s);
char* smelt_str_itoa(int val, char* buf, int buf_size);
int smelt_str_len(const char* s);
int smelt_str_char_at(const char* s, int idx);
char* smelt_str_join(const char** parts, int count, const char* sep);

#ifdef __cplusplus
}
#endif

#endif
