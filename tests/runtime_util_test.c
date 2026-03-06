#include "runtime/smelt_http.h"
#include "runtime/smelt_math.h"
#include "runtime/smelt_shell.h"
#include "runtime/smelt_str.h"

#include <stdio.h>
#include <string.h>

int main(void) {
    smelt_str s = smelt_str_from_cstr("Smelt Tools");
    smelt_str up;
    smelt_str low;
    int fd;

    if (!smelt_str_contains_cstr(&s, "Tools")) {
        fprintf(stderr, "contains failed\n");
        return 1;
    }

    up = smelt_str_upper(&s);
    low = smelt_str_lower(&s);

    if (strcmp(up.data, "SMELT TOOLS") != 0) {
        fprintf(stderr, "upper failed\n");
        return 1;
    }
    if (strcmp(low.data, "smelt tools") != 0) {
        fprintf(stderr, "lower failed\n");
        return 1;
    }

    smelt_str_free(&up);
    smelt_str_free(&low);
    smelt_str_free(&s);

    if (smelt_math_clamp_i32(99, 0, 10) != 10) {
        fprintf(stderr, "clamp failed\n");
        return 1;
    }
    if (smelt_math_lerp_f64(0.0, 10.0, 0.25) != 2.5) {
        fprintf(stderr, "lerp failed\n");
        return 1;
    }

    fd = smelt_http_listen(0, 8);
    if (fd < 0) {
        fprintf(stderr, "http listen failed\n");
        return 1;
    }
    smelt_http_close(fd);

    if (smelt_shell_exec("true") != 0) {
        fprintf(stderr, "shell exec failed\n");
        return 1;
    }

    printf("runtime util tests passed\n");
    return 0;
}
