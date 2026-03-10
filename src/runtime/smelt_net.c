#include "smelt_runtime.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int smelt_net_tcp_listen(int port, int backlog) {
    int fd;
    int yes = 1;
    struct sockaddr_in addr;

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        close(fd);
        return -1;
    }
    if (listen(fd, backlog > 0 ? backlog : 16) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int smelt_net_tcp_accept(int server_fd) {
    return accept(server_fd, 0, 0);
}

int smelt_net_tcp_connect(const char* host, int port) {
    int fd;
    struct sockaddr_in addr;
    const char* use_host = host ? host : "127.0.0.1";

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, use_host, &addr.sin_addr) != 1) {
        close(fd);
        return -1;
    }

    if (connect(fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int smelt_net_tcp_read(int fd, char* buf, int max_bytes) {
    if (!buf || max_bytes <= 0) {
        return -1;
    }
    return (int)read(fd, buf, (size_t)max_bytes);
}

int smelt_net_tcp_write(int fd, const char* buf, int len) {
    int sent = 0;
    int n;

    if (!buf || len < 0) {
        return -1;
    }

    while (sent < len) {
        n = (int)write(fd, buf + sent, (size_t)(len - sent));
        if (n <= 0) {
            return -1;
        }
        sent += n;
    }
    return sent;
}

int smelt_net_tcp_write_cstr(int fd, const char* s) {
    if (!s) {
        return -1;
    }
    return smelt_net_tcp_write(fd, s, (int)strlen(s));
}

int smelt_net_tcp_write_line(int fd, const char* s) {
    if (smelt_net_tcp_write_cstr(fd, s ? s : "") < 0) {
        return -1;
    }
    return smelt_net_tcp_write(fd, "\n", 1);
}

int smelt_net_tcp_read_line(int fd, char* buf, int max_bytes) {
    int len = 0;
    int n = -1;
    char c;

    if (!buf || max_bytes <= 1) {
        return -1;
    }

    while (len < max_bytes - 1) {
        n = smelt_net_tcp_read(fd, &c, 1);
        if (n <= 0) {
            break;
        }
        if (c == '\n') {
            break;
        }
        if (c != '\r') {
            buf[len++] = c;
        }
    }
    buf[len] = '\0';
    if (len == 0 && n <= 0) {
        return n;
    }
    return len;
}

int smelt_net_tcp_wait_readable(int fd, int timeout_ms) {
    fd_set rfds;
    struct timeval tv;

    if (fd < 0) {
        return -1;
    }

    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = (timeout_ms % 1000) * 1000;
    return select(fd + 1, &rfds, 0, 0, &tv);
}

void smelt_net_tcp_close(int fd) {
    if (fd >= 0) {
        close(fd);
    }
}

int smelt_net_tcp_echo_server_once(int port) {
    int server_fd;
    int client_fd;
    char buf[2048];
    int n;

    server_fd = smelt_net_tcp_listen(port, 8);
    if (server_fd < 0) {
        return 1;
    }

    client_fd = smelt_net_tcp_accept(server_fd);
    if (client_fd < 0) {
        smelt_net_tcp_close(server_fd);
        return 1;
    }

    n = smelt_net_tcp_read(client_fd, buf, (int)sizeof(buf));
    if (n < 0) {
        smelt_net_tcp_close(client_fd);
        smelt_net_tcp_close(server_fd);
        return 1;
    }
    if (n > 0 && smelt_net_tcp_write(client_fd, buf, n) != n) {
        smelt_net_tcp_close(client_fd);
        smelt_net_tcp_close(server_fd);
        return 1;
    }

    smelt_net_tcp_close(client_fd);
    smelt_net_tcp_close(server_fd);
    return 0;
}

int smelt_net_tcp_echo_client_once(const char* host, int port, const char* msg) {
    int fd;
    int n;
    char resp[4096];
    const char* use_msg = msg ? msg : "ping from tcp_echo";
    int msg_len = (int)strlen(use_msg);

    fd = smelt_net_tcp_connect(host, port);
    if (fd < 0) {
        return 1;
    }

    if (smelt_net_tcp_write(fd, use_msg, msg_len) != msg_len) {
        smelt_net_tcp_close(fd);
        return 1;
    }

    n = smelt_net_tcp_read(fd, resp, (int)sizeof(resp) - 1);
    if (n < 0) {
        smelt_net_tcp_close(fd);
        return 1;
    }
    resp[n] = '\0';

    printf("%s", resp);
    smelt_net_tcp_close(fd);
    return 0;
}
