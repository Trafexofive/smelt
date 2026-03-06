#include "ncurses.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

static int open_conn(const char* host, int port) {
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

static int fetch_http(const char* host, int port, const char* path, char* out, int cap) {
    int fd;
    char req[512];
    int req_n;
    int n;
    int total = 0;

    fd = open_conn(host, port);
    if (fd < 0) {
        return -1;
    }

    req_n = snprintf(req, sizeof(req),
                     "GET %s HTTP/1.1\r\n"
                     "Host: %s:%d\r\n"
                     "Connection: close\r\n\r\n",
                     path, host, port);
    if (req_n <= 0 || req_n >= (int)sizeof(req)) {
        close(fd);
        return -1;
    }

    if (write(fd, req, (size_t)req_n) != req_n) {
        close(fd);
        return -1;
    }

    while ((n = (int)read(fd, out + total, (size_t)(cap - total - 1))) > 0) {
        total += n;
        if (total >= cap - 1) {
            break;
        }
    }
    out[total] = '\0';
    close(fd);
    return total;
}

static const char* response_body(const char* full) {
    const char* p;
    if (!full) {
        return "";
    }
    p = strstr(full, "\r\n\r\n");
    if (!p) {
        return full;
    }
    return p + 4;
}

int main(int argc, char** argv) {
    const char* host = "127.0.0.1";
    int port = 18081;
    const char* path = "/health";
    int headless = 0;
    char resp[8192];
    int n;
    const char* body;

    int i;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--host") == 0 && i + 1 < argc) {
            host = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--path") == 0 && i + 1 < argc) {
            path = argv[++i];
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        }
    }

    n = fetch_http(host, port, path, resp, (int)sizeof(resp));
    if (n < 0) {
        fprintf(stderr, "client request failed\n");
        return 1;
    }

    body = response_body(resp);

    if (headless) {
        printf("%s", body);
        return 0;
    }

    if (initscr() == 0) {
        fprintf(stderr, "failed to init ncurses\n");
        return 1;
    }
    cbreak();
    noecho();
    keypad(stdscr, 1);

    mvprintw(0, 0, "HTTP %s:%d%s", host, port, path);
    mvprintw(2, 0, "Response:");
    mvprintw(3, 0, "%s", body);
    mvprintw(5, 0, "Press any key to exit");
    refresh();
    getch();
    endwin();
    return 0;
}
