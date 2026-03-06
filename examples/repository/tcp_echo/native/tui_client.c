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

int main(int argc, char** argv) {
    const char* host = "127.0.0.1";
    int port = 19090;
    const char* message = "ping from tcp_echo";
    int headless = 0;
    int fd;
    int n;
    char resp[4096];

    int i;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--host") == 0 && i + 1 < argc) {
            host = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--msg") == 0 && i + 1 < argc) {
            message = argv[++i];
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        }
    }

    fd = open_conn(host, port);
    if (fd < 0) {
        fprintf(stderr, "tcp connect failed\n");
        return 1;
    }

    if (write(fd, message, strlen(message)) < 0) {
        fprintf(stderr, "tcp write failed\n");
        close(fd);
        return 1;
    }

    n = (int)read(fd, resp, sizeof(resp) - 1);
    if (n < 0) {
        fprintf(stderr, "tcp read failed\n");
        close(fd);
        return 1;
    }
    resp[n] = '\0';
    close(fd);

    if (headless) {
        printf("%s", resp);
        return 0;
    }

    if (initscr() == 0) {
        fprintf(stderr, "failed to init ncurses\n");
        return 1;
    }
    cbreak();
    noecho();
    keypad(stdscr, 1);

    mvprintw(0, 0, "TCP Echo %s:%d", host, port);
    mvprintw(2, 0, "Sent: %s", message);
    mvprintw(3, 0, "Recv: %s", resp);
    mvprintw(5, 0, "Press any key to exit");
    refresh();
    getch();
    endwin();

    return 0;
}
