#include "smelt_net.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static int smelt_net_open_conn(const char* host, int port) {
    int fd;
    struct sockaddr_in addr;

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, host, &addr.sin_addr) != 1) {
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int smelt_net_tcp_echo_server_once(int port) {
    int server_fd;
    int client_fd;
    int yes = 1;
    struct sockaddr_in addr;
    char buf[2048];
    int n;

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        return 1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        close(server_fd);
        return 1;
    }
    if (listen(server_fd, 8) != 0) {
        close(server_fd);
        return 1;
    }

    client_fd = accept(server_fd, 0, 0);
    if (client_fd < 0) {
        close(server_fd);
        return 1;
    }

    n = (int)read(client_fd, buf, sizeof(buf));
    if (n < 0) {
        close(client_fd);
        close(server_fd);
        return 1;
    }
    if (n > 0) {
        if (write(client_fd, buf, (size_t)n) != n) {
            close(client_fd);
            close(server_fd);
            return 1;
        }
    }

    close(client_fd);
    close(server_fd);
    return 0;
}

int smelt_net_tcp_echo_client_once(const char* host, int port, const char* msg) {
    int fd;
    int n;
    char resp[4096];
    const char* use_host = host ? host : "127.0.0.1";
    const char* use_msg = msg ? msg : "ping from tcp_echo";

    fd = smelt_net_open_conn(use_host, port);
    if (fd < 0) {
        return 1;
    }

    if (write(fd, use_msg, strlen(use_msg)) < 0) {
        close(fd);
        return 1;
    }

    n = (int)read(fd, resp, sizeof(resp) - 1);
    if (n < 0) {
        close(fd);
        return 1;
    }
    resp[n] = '\0';

    printf("%s", resp);
    close(fd);
    return 0;
}
