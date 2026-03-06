module main

int? parse(str s) {
    if s == "" { return null }
    return 1
}

int main() {
    *byte buf = malloc(32)
    v = parse("42")
    if v == null {
        free(buf)
        return 1
    }
    free(buf)
    return 0
}
