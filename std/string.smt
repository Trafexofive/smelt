module string

extern "string.h" {
    int strlen(str s)
    any strstr(str haystack, str needle)
    int strcmp(str a, str b)
}

int len(str s) {
    return strlen(s)
}

bool contains(str s, str needle) {
    return strstr(s, needle) != null
}

bool eq(str a, str b) {
    return strcmp(a, b) == 0
}
