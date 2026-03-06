#include "ncurses.h"
#include "smelt_net.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv) {
    const char* host = "127.0.0.1";
    int port = 19090;
    const char* message = "ping from tcp_echo";
    int headless = 0;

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

    if (headless) {
        return smelt_net_tcp_echo_client_once(host, port, message);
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
    mvprintw(4, 0, "Echo:");
    refresh();

    (void)smelt_net_tcp_echo_client_once(host, port, message);

    mvprintw(6, 0, "Press any key to exit");
    refresh();
    getch();
    endwin();

    return 0;
}
