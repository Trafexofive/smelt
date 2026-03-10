#include "smelt_runtime.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int smelt_http_listen(int port, int backlog) {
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

int smelt_http_accept(int server_fd) {
    return accept(server_fd, 0, 0);
}

int smelt_http_write_text(int client_fd, int status_code, const char* status_text, const char* body) {
    char head[512];
    int body_len = (int)(body ? strlen(body) : 0);
    int n = snprintf(head, sizeof(head),
                     "HTTP/1.1 %d %s\r\n"
                     "Content-Type: text/plain; charset=utf-8\r\n"
                     "Content-Length: %d\r\n"
                     "Connection: close\r\n\r\n",
                     status_code, status_text ? status_text : "OK", body_len);
    if (n <= 0 || n >= (int)sizeof(head)) {
        return -1;
    }

    if (write(client_fd, head, (size_t)n) != n) {
        return -1;
    }
    if (body_len > 0) {
        if (write(client_fd, body, (size_t)body_len) != body_len) {
            return -1;
        }
    }
    return 0;
}

int smelt_http_read_request(int client_fd, char* buf, int max_bytes) {
    if (!buf || max_bytes <= 0) {
        return -1;
    }
    return (int)read(client_fd, buf, (size_t)max_bytes);
}

int smelt_http_read_request_line(int client_fd, char* method, int method_cap, char* path, int path_cap) {
    char buf[2048];
    int n;
    char* eol;
    char* sp1;
    char* sp2;
    int mlen;
    int plen;

    if (!method || method_cap <= 1 || !path || path_cap <= 1) {
        return -1;
    }

    n = smelt_http_read_request(client_fd, buf, (int)sizeof(buf) - 1);
    if (n <= 0) {
        return -1;
    }
    buf[n] = '\0';

    eol = strstr(buf, "\r\n");
    if (!eol) {
        eol = strchr(buf, '\n');
    }
    if (eol) {
        *eol = '\0';
    }

    sp1 = strchr(buf, ' ');
    if (!sp1) {
        return -1;
    }
    *sp1 = '\0';
    sp2 = strchr(sp1 + 1, ' ');
    if (!sp2) {
        return -1;
    }
    *sp2 = '\0';

    mlen = (int)strlen(buf);
    plen = (int)strlen(sp1 + 1);
    if (mlen >= method_cap) {
        mlen = method_cap - 1;
    }
    if (plen >= path_cap) {
        plen = path_cap - 1;
    }

    memcpy(method, buf, (size_t)mlen);
    method[mlen] = '\0';
    memcpy(path, sp1 + 1, (size_t)plen);
    path[plen] = '\0';
    return 0;
}

void smelt_http_close(int fd) {
    if (fd >= 0) {
        close(fd);
    }
}
