module string

// Core string operations for TUI applications

extern "smelt_str.h" {
    str smelt_str_format_int(int val)
    str smelt_str_format_float(f64 val, int precision)
    str smelt_str_repeat(str s, int count)
    str smelt_str_pad_left(str s, int width, str pad_char)
    str smelt_str_pad_right(str s, int width, str pad_char)
    str smelt_str_substr(str s, int start, int len)
    int smelt_str_parse_int(str s)
    f64 smelt_str_parse_float(str s)
    int smelt_str_len(str s)
}

// Wrapper functions with Smelt conventions
str format_int(int val) {
    return smelt_str_format_int(val)
}

str format_float(f64 val, int precision) {
    return smelt_str_format_float(val, precision)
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

str substr(str s, int start, int len) {
    return smelt_str_substr(s, start, len)
}

int parse_int(str s) {
    return smelt_str_parse_int(s)
}

f64 parse_float(str s) {
    return smelt_str_parse_float(s)
}

int len(str s) {
    return smelt_str_len(s)
}

// Helper functions built from primitives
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

str trim(str s) {
    return s
}
