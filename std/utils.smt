module utils

extern "stdlib.h" {
    int atoi(str s)
    f64 atof(str s)
}

int parse_int(str s) {
    return atoi(s)
}

f64 parse_f64(str s) {
    return atof(s)
}
