#include "runtime/smelt_http.h"
#include "runtime/smelt_math.h"
#include "runtime/smelt_net.h"
#include "runtime/smelt_shell.h"
#include "runtime/smelt_str.h"

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

struct echo_server_args {
    int port;
    int rc;
};

static void* run_echo_server(void* ptr) {
    struct echo_server_args* args = (struct echo_server_args*)ptr;
    args->rc = smelt_net_tcp_echo_server_once(args->port);
    return 0;
}

int main(void) {
    smelt_str s = smelt_str_from_cstr("Smelt Tools");
    smelt_str up;
    smelt_str low;
    int fd;
    struct echo_server_args args;
    pthread_t th;
    int started;
    int cfd;
    char line[128];
    int n;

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

    args.port = 19191;
    args.rc = 1;
    started = pthread_create(&th, 0, run_echo_server, &args);
    if (started != 0) {
        fprintf(stderr, "echo server thread failed\n");
        return 1;
    }
    sleep(1);
    cfd = smelt_net_tcp_connect("127.0.0.1", args.port);
    if (cfd < 0) {
        fprintf(stderr, "tcp connect failed\n");
        return 1;
    }
    if (smelt_net_tcp_write_line(cfd, "runtime-echo") < 0) {
        fprintf(stderr, "tcp write_line failed\n");
        return 1;
    }
    if (smelt_net_tcp_wait_readable(cfd, 2000) <= 0) {
        fprintf(stderr, "tcp wait_readable failed\n");
        return 1;
    }
    n = smelt_net_tcp_read_line(cfd, line, (int)sizeof(line));
    if (n <= 0) {
        fprintf(stderr, "tcp read_line failed\n");
        return 1;
    }
    if (strcmp(line, "runtime-echo") != 0) {
        fprintf(stderr, "tcp roundtrip mismatch\n");
        return 1;
    }
    smelt_net_tcp_close(cfd);
    (void)pthread_join(th, 0);
    if (args.rc != 0) {
        fprintf(stderr, "echo server failed\n");
        return 1;
    }

    printf("runtime util tests passed\n");
    return 0;
}
