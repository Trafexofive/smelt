module string

// ============================================================================
// String Module - Functional API
// Core string operations for Smelt
// ============================================================================

extern "smelt_str.h" {
    str smelt_str_concat_raw(str a, str b)
    int smelt_str_eq_raw(str a, str b)
    int smelt_str_len(str s)
    int smelt_str_char_at(str s, int idx)
    str smelt_str_substr(str s, int start, int len)
    int smelt_str_contains_cstr_raw(str haystack, str needle)
    str smelt_str_upper_cstr(str s)
    str smelt_str_lower_cstr(str s)
    str smelt_str_repeat(str s, int count)
    str smelt_str_pad_left(str s, int width, str pad_char)
    str smelt_str_pad_right(str s, int width, str pad_char)
    str smelt_str_trim(str s)
    int smelt_str_parse_int(str s)
    f64 smelt_str_parse_float(str s)
    str smelt_str_format_int(int val)
    str smelt_str_format_float(f64 val, int precision)
}

// ----------------------------------------------------------------------------
// Core Functions
// ----------------------------------------------------------------------------

str format_int(int val) {
    return smelt_str_format_int(val)
}

str format_float(f64 val, int precision) {
    return smelt_str_format_float(val, precision)
}

int len(str s) {
    return smelt_str_len(s)
}

str substr(str s, int start, int len) {
    return smelt_str_substr(s, start, len)
}

int parse_int(str s) {
    return smelt_str_parse_int(s)
}

f64 parse_float(str s) {
    return smelt_str_parse_float(s)
}

str trim(str s) {
    return smelt_str_trim(s)
}

str upper(str s) {
    return smelt_str_upper_cstr(s)
}

str lower(str s) {
    return smelt_str_lower_cstr(s)
}

bool contains(str s, str needle) {
    return smelt_str_contains_cstr_raw(s, needle) != 0
}

str repeat(str s, int count) {
    return smelt_str_repeat(s, count)
}

str pad_left(str s, int width, str pad_char) {
    return smelt_str_pad_left(s, width, pad_char)
}

str pad_right(str s, int width, str pad_char) {
    return smelt_str_pad_right(s, width, pad_char)
}

// ----------------------------------------------------------------------------
// Helper Functions
// ----------------------------------------------------------------------------

str left(str s, int n) {
    return substr(s, 0, n)
}

str right(str s, int n) {
    slen = len(s)
    if n >= slen { return s }
    return substr(s, slen - n, n)
}

str center(str s, int width, str pad_char) {
    slen = len(s)
    if slen >= width { return s }
    total_pad = width - slen
    left_pad = total_pad / 2
    right_pad = total_pad - left_pad
    return repeat(pad_char, left_pad) + s + repeat(pad_char, right_pad)
}

bool starts_with(str s, str prefix) {
    plen = len(prefix)
    slen = len(s)
    if plen > slen { return false }
    return substr(s, 0, plen) == prefix
}

bool ends_with(str s, str suffix) {
    plen = len(suffix)
    slen = len(s)
    if plen > slen { return false }
    return substr(s, slen - plen, plen) == suffix
}

str char_at(str s, int index) {
    c = smelt_str_char_at(s, index)
    if c == 0 { return "" }
    return " "
}
