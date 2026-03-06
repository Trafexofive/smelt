#include "ncurses.h"
#include "smelt_net.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>

#define HIST_MAX 256
#define LINE_MAX 512

static int socket_read_lines(int fd, char* carry, int carry_cap, char lines[][LINE_MAX], int max_lines) {
    fd_set rfds;
    struct timeval tv;
    char buf[512];
    int got = 0;
    int n;

    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    tv.tv_sec = 0;
    tv.tv_usec = 0;

    if (select(fd + 1, &rfds, 0, 0, &tv) <= 0) {
        return 0;
    }

    n = smelt_net_tcp_read(fd, buf, (int)sizeof(buf) - 1);
    if (n <= 0) {
        return -1;
    }
    buf[n] = '\0';

    if ((int)strlen(carry) + n >= carry_cap - 1) {
        carry[0] = '\0';
    }
    strcat(carry, buf);

    while (got < max_lines) {
        char* nl = strchr(carry, '\n');
        size_t len;
        if (!nl) {
            break;
        }
        *nl = '\0';
        len = strlen(carry);
        if (len >= LINE_MAX) {
            len = LINE_MAX - 1;
        }
        memcpy(lines[got], carry, len);
        lines[got][len] = '\0';
        ++got;
        memmove(carry, nl + 1, strlen(nl + 1) + 1);
    }

    return got;
}

static void copy_line(char* dst, const char* src) {
    size_t n = 0;
    while (n < (size_t)(LINE_MAX - 1) && src[n] != '\0') {
        ++n;
    }
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static int send_line(int fd, const char* s) {
    char out[LINE_MAX + 2];
    size_t len;

    if (!s) {
        return 0;
    }
    len = strlen(s);
    if (len >= LINE_MAX) {
        len = LINE_MAX - 1;
    }
    memcpy(out, s, len);
    out[len] = '\n';
    out[len + 1] = '\0';

    return smelt_net_tcp_write(fd, out, (int)len + 1) > 0 ? 0 : 1;
}

static int run_headless(const char* host, int port, const char* nick, const char* msg, int timeout_sec) {
    int fd;
    char carry[2048];
    time_t end_at;

    carry[0] = '\0';

    fd = smelt_net_tcp_connect(host, port);
    if (fd < 0) {
        fprintf(stderr, "connect failed\n");
        return 1;
    }

    {
        char nick_line[128];
        snprintf(nick_line, sizeof(nick_line), "/nick %s", nick ? nick : "smelt");
        (void)send_line(fd, nick_line);
    }

    if (msg && msg[0] != '\0') {
        (void)send_line(fd, msg);
    }

    end_at = time(0) + (timeout_sec > 0 ? timeout_sec : 3);
    while (time(0) < end_at) {
        char lines[32][LINE_MAX];
        int i;
        int n = socket_read_lines(fd, carry, (int)sizeof(carry), lines, 32);
        if (n < 0) {
            break;
        }
        for (i = 0; i < n; ++i) {
            printf("%s\n", lines[i]);
        }
        fflush(stdout);
        usleep(200000);
    }

    (void)send_line(fd, "/quit");
    smelt_net_tcp_close(fd);
    return 0;
}

int main(int argc, char** argv) {
    const char* host = "127.0.0.1";
    int port = 19090;
    const char* nick = "smelt";
    const char* message = "";
    int headless = 0;
    int timeout_sec = 4;
    int fd;
    int rows;
    int cols;
    char carry[2048];
    char history[HIST_MAX][LINE_MAX];
    int hist_len = 0;
    char input[LINE_MAX];
    int input_len = 0;

    int i;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--host") == 0 && i + 1 < argc) {
            host = argv[++i];
        } else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--nick") == 0 && i + 1 < argc) {
            nick = argv[++i];
        } else if (strcmp(argv[i], "--msg") == 0 && i + 1 < argc) {
            message = argv[++i];
        } else if (strcmp(argv[i], "--timeout") == 0 && i + 1 < argc) {
            timeout_sec = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--headless") == 0) {
            headless = 1;
        }
    }

    if (headless) {
        return run_headless(host, port, nick, message, timeout_sec);
    }

    fd = smelt_net_tcp_connect(host, port);
    if (fd < 0) {
        fprintf(stderr, "connect failed\n");
        return 1;
    }

    {
        char nick_line[128];
        snprintf(nick_line, sizeof(nick_line), "/nick %s", nick);
        (void)send_line(fd, nick_line);
    }

    if (message[0] != '\0') {
        (void)send_line(fd, message);
    }

    if (initscr() == 0) {
        smelt_net_tcp_close(fd);
        fprintf(stderr, "failed to init ncurses\n");
        return 1;
    }

    cbreak();
    noecho();
    keypad(stdscr, 1);
    nodelay(stdscr, 1);

    carry[0] = '\0';
    input[0] = '\0';

    while (1) {
        int ch;
        int n;
        char lines[32][LINE_MAX];
        int start;
        int y;

        n = socket_read_lines(fd, carry, (int)sizeof(carry), lines, 32);
        if (n < 0) {
            break;
        }
        for (i = 0; i < n; ++i) {
            if (hist_len < HIST_MAX) {
                copy_line(history[hist_len], lines[i]);
                ++hist_len;
            } else {
                memmove(history, history + 1, (HIST_MAX - 1) * LINE_MAX);
                copy_line(history[HIST_MAX - 1], lines[i]);
            }
        }

        getmaxyx(stdscr, rows, cols);
        erase();
        mvprintw(0, 0, "TCP Chat %s:%d as %s", host, port, nick);
        mvprintw(rows - 2, 0, "> %s", input);
        mvprintw(rows - 1, 0, "ENTER=send  /quit=exit");

        start = hist_len - (rows - 4);
        if (start < 0) {
            start = 0;
        }
        y = 2;
        for (i = start; i < hist_len && y < rows - 2; ++i, ++y) {
            mvprintw(y, 0, "%.*s", cols - 1, history[i]);
        }
        refresh();

        ch = getch();
        if (ch == ERR) {
            usleep(30000);
            continue;
        }
        if (ch == '\n' || ch == '\r') {
            input[input_len] = '\0';
            if (input_len > 0) {
                (void)send_line(fd, input);
                if (strcmp(input, "/quit") == 0) {
                    break;
                }
                input_len = 0;
                input[0] = '\0';
            }
            continue;
        }
        if (ch == KEY_BACKSPACE || ch == 127 || ch == 8) {
            if (input_len > 0) {
                --input_len;
                input[input_len] = '\0';
            }
            continue;
        }
        if (isprint(ch) && input_len < LINE_MAX - 2) {
            input[input_len++] = (char)ch;
            input[input_len] = '\0';
        }
    }

    endwin();
    smelt_net_tcp_close(fd);
    return 0;
}
