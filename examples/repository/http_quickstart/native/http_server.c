#include "smelt_http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* pick_body(const char* req) {
    if (!req) {
        return "{\"ok\":false,\"error\":\"empty request\"}\n";
    }
    if (strstr(req, "GET /health ")) {
        return "{\"ok\":true,\"service\":\"http_quickstart\"}\n";
    }
    return "smelt http_quickstart server\n";
}

int main(int argc, char** argv) {
    int port = 18081;
    int server_fd;
    int client_fd;
    int n;
    char req[4096];
    const char* body;

    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0) {
            fprintf(stderr, "invalid port: %s\n", argv[1]);
            return 1;
        }
    }

    server_fd = smelt_http_listen(port, 16);
    if (server_fd < 0) {
        fprintf(stderr, "failed to listen on port %d\n", port);
        return 1;
    }

    client_fd = smelt_http_accept(server_fd);
    if (client_fd < 0) {
        fprintf(stderr, "failed to accept client\n");
        smelt_http_close(server_fd);
        return 1;
    }

    n = smelt_http_read_request(client_fd, req, (int)sizeof(req) - 1);
    if (n < 0) {
        fprintf(stderr, "failed to read request\n");
        smelt_http_close(client_fd);
        smelt_http_close(server_fd);
        return 1;
    }
    req[n] = '\0';

    body = pick_body(req);
    if (smelt_http_write_text(client_fd, 200, "OK", body) != 0) {
        fprintf(stderr, "failed to write response\n");
        smelt_http_close(client_fd);
        smelt_http_close(server_fd);
        return 1;
    }

    smelt_http_close(client_fd);
    smelt_http_close(server_fd);
    return 0;
}
