#include "smelt_net.h"

#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_CLIENTS 64
#define LINE_CAP 1024

typedef struct {
    int fd;
    int active;
    char nick[32];
    pthread_t tid;
} chat_client;

typedef struct {
    int slot;
} client_arg;

static chat_client g_clients[MAX_CLIENTS];
static pthread_mutex_t g_clients_mu = PTHREAD_MUTEX_INITIALIZER;
static volatile sig_atomic_t g_running = 1;
static int g_listen_fd = -1;
static int g_max_clients = 0;
static int g_accepted_clients = 0;
static int g_completed_clients = 0;

static void trim_eol(char* s) {
    int n;
    if (!s) {
        return;
    }
    n = (int)strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        --n;
    }
}

static int read_line(int fd, char* out, int cap) {
    int len = 0;
    int n;
    char c;

    if (!out || cap <= 1) {
        return -1;
    }

    while (len < cap - 1) {
        n = smelt_net_tcp_read(fd, &c, 1);
        if (n == 0) {
            break;
        }
        if (n < 0) {
            return -1;
        }
        if (c == '\n') {
            break;
        }
        if (c != '\r') {
            out[len++] = c;
        }
    }
    out[len] = '\0';
    if (len == 0 && n == 0) {
        return 0;
    }
    return len;
}

static void write_line_fd(int fd, const char* s) {
    if (!s) {
        return;
    }
    (void)smelt_net_tcp_write(fd, s, (int)strlen(s));
}

static void broadcast_line(const char* line) {
    int i;
    pthread_mutex_lock(&g_clients_mu);
    for (i = 0; i < MAX_CLIENTS; ++i) {
        if (g_clients[i].active) {
            write_line_fd(g_clients[i].fd, line);
        }
    }
    pthread_mutex_unlock(&g_clients_mu);
}

static void make_nick(char* out, int out_cap, int fd) {
    snprintf(out, (size_t)out_cap, "guest%d", fd);
}

static void mark_client_done(int slot) {
    pthread_mutex_lock(&g_clients_mu);
    if (slot >= 0 && slot < MAX_CLIENTS) {
        g_clients[slot].active = 0;
        g_clients[slot].fd = -1;
        g_clients[slot].nick[0] = '\0';
    }
    ++g_completed_clients;
    pthread_mutex_unlock(&g_clients_mu);
}

static void* client_main(void* ptr) {
    client_arg* arg = (client_arg*)ptr;
    int slot = arg ? arg->slot : -1;
    int fd;
    char line[LINE_CAP];
    char nick[32];
    char out[LINE_CAP + 80];
    int n;

    if (arg) {
        free(arg);
    }
    if (slot < 0 || slot >= MAX_CLIENTS) {
        return 0;
    }

    pthread_mutex_lock(&g_clients_mu);
    fd = g_clients[slot].fd;
    make_nick(nick, (int)sizeof(nick), fd);
    pthread_mutex_unlock(&g_clients_mu);

    write_line_fd(fd, "Welcome. Set nick with /nick <name> and chat. /quit to leave.\n");

    while (g_running) {
        n = read_line(fd, line, (int)sizeof(line));
        if (n <= 0) {
            break;
        }
        trim_eol(line);
        if (line[0] == '\0') {
            continue;
        }

        if (strncmp(line, "/nick ", 6) == 0) {
            strncpy(nick, line + 6, sizeof(nick) - 1);
            nick[sizeof(nick) - 1] = '\0';
            trim_eol(nick);
            if (nick[0] == '\0') {
                make_nick(nick, (int)sizeof(nick), fd);
            }
            pthread_mutex_lock(&g_clients_mu);
            snprintf(g_clients[slot].nick, sizeof(g_clients[slot].nick), "%s", nick);
            pthread_mutex_unlock(&g_clients_mu);
            snprintf(out, sizeof(out), "* %s is now known as %s\n", nick, nick);
            broadcast_line(out);
            continue;
        }

        if (strcmp(line, "/quit") == 0) {
            break;
        }

        snprintf(out, sizeof(out), "[%s] %s\n", nick, line);
        broadcast_line(out);
    }

    snprintf(out, sizeof(out), "* %s left\n", nick);
    broadcast_line(out);
    smelt_net_tcp_close(fd);
    mark_client_done(slot);
    return 0;
}

static int add_client(int fd) {
    int i;
    pthread_mutex_lock(&g_clients_mu);
    for (i = 0; i < MAX_CLIENTS; ++i) {
        if (!g_clients[i].active) {
            g_clients[i].active = 1;
            g_clients[i].fd = fd;
            g_clients[i].nick[0] = '\0';
            pthread_mutex_unlock(&g_clients_mu);
            return i;
        }
    }
    pthread_mutex_unlock(&g_clients_mu);
    return -1;
}

static void on_signal(int sig) {
    (void)sig;
    g_running = 0;
    if (g_listen_fd >= 0) {
        smelt_net_tcp_close(g_listen_fd);
        g_listen_fd = -1;
    }
}

int main(int argc, char** argv) {
    int port = 19090;
    int i;

    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--max-clients") == 0 && i + 1 < argc) {
            g_max_clients = atoi(argv[++i]);
        } else if (argv[i][0] != '-') {
            port = atoi(argv[i]);
        }
    }

    if (port <= 0) {
        fprintf(stderr, "invalid port\n");
        return 1;
    }

    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    g_listen_fd = smelt_net_tcp_listen(port, 64);
    if (g_listen_fd < 0) {
        fprintf(stderr, "listen failed on %d\n", port);
        return 1;
    }

    printf("tcp_chat server listening on %d\n", port);
    fflush(stdout);

    while (g_running) {
        int fd;
        int slot;
        client_arg* carg;

        if (g_max_clients > 0 && g_accepted_clients >= g_max_clients) {
            break;
        }

        fd = smelt_net_tcp_accept(g_listen_fd);
        if (fd < 0) {
            if (!g_running) {
                break;
            }
            continue;
        }

        slot = add_client(fd);
        if (slot < 0) {
            write_line_fd(fd, "server full\n");
            smelt_net_tcp_close(fd);
            continue;
        }

        ++g_accepted_clients;
        carg = (client_arg*)malloc(sizeof(client_arg));
        if (!carg) {
            smelt_net_tcp_close(fd);
            mark_client_done(slot);
            continue;
        }
        carg->slot = slot;

        if (pthread_create(&g_clients[slot].tid, 0, client_main, carg) != 0) {
            free(carg);
            smelt_net_tcp_close(fd);
            mark_client_done(slot);
            continue;
        }
        pthread_detach(g_clients[slot].tid);
    }

    if (g_max_clients > 0) {
        while (g_completed_clients < g_accepted_clients) {
            usleep(100000);
        }
    }

    if (g_listen_fd >= 0) {
        smelt_net_tcp_close(g_listen_fd);
    }
    return 0;
}
