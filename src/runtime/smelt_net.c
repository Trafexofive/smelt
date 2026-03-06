#include "smelt_net.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <time.h>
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

#define SMELT_CHAT_MAX_CLIENTS 64
#define SMELT_CHAT_LINE_CAP 1024

typedef struct {
    int fd;
    int active;
    char nick[32];
    pthread_t tid;
} smelt_chat_client;

typedef struct {
    int slot;
} smelt_chat_arg;

static smelt_chat_client g_chat_clients[SMELT_CHAT_MAX_CLIENTS];
static pthread_mutex_t g_chat_mu = PTHREAD_MUTEX_INITIALIZER;
static volatile sig_atomic_t g_chat_running = 1;
static int g_chat_listen_fd = -1;
static int g_chat_max_clients = 0;
static int g_chat_accepted_clients = 0;
static int g_chat_completed_clients = 0;

static int smelt_chat_read_line(int fd, char* out, int cap) {
    int len = 0;
    int n = -1;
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

static void smelt_chat_write_line(int fd, const char* s) {
    if (!s) {
        return;
    }
    (void)smelt_net_tcp_write(fd, s, (int)strlen(s));
}

static void smelt_chat_broadcast(const char* line) {
    int i;
    pthread_mutex_lock(&g_chat_mu);
    for (i = 0; i < SMELT_CHAT_MAX_CLIENTS; ++i) {
        if (g_chat_clients[i].active) {
            smelt_chat_write_line(g_chat_clients[i].fd, line);
        }
    }
    pthread_mutex_unlock(&g_chat_mu);
}

static int smelt_chat_add_client(int fd) {
    int i;
    pthread_mutex_lock(&g_chat_mu);
    for (i = 0; i < SMELT_CHAT_MAX_CLIENTS; ++i) {
        if (!g_chat_clients[i].active) {
            g_chat_clients[i].active = 1;
            g_chat_clients[i].fd = fd;
            g_chat_clients[i].nick[0] = '\0';
            pthread_mutex_unlock(&g_chat_mu);
            return i;
        }
    }
    pthread_mutex_unlock(&g_chat_mu);
    return -1;
}

static void smelt_chat_mark_done(int slot) {
    pthread_mutex_lock(&g_chat_mu);
    if (slot >= 0 && slot < SMELT_CHAT_MAX_CLIENTS) {
        g_chat_clients[slot].active = 0;
        g_chat_clients[slot].fd = -1;
        g_chat_clients[slot].nick[0] = '\0';
    }
    ++g_chat_completed_clients;
    pthread_mutex_unlock(&g_chat_mu);
}

static void* smelt_chat_client_main(void* ptr) {
    smelt_chat_arg* arg = (smelt_chat_arg*)ptr;
    int slot = arg ? arg->slot : -1;
    int fd;
    char line[SMELT_CHAT_LINE_CAP];
    char nick[32];
    char out[SMELT_CHAT_LINE_CAP + 80];
    int n;

    if (arg) {
        free(arg);
    }
    if (slot < 0 || slot >= SMELT_CHAT_MAX_CLIENTS) {
        return 0;
    }

    pthread_mutex_lock(&g_chat_mu);
    fd = g_chat_clients[slot].fd;
    snprintf(nick, sizeof(nick), "guest%d", fd);
    pthread_mutex_unlock(&g_chat_mu);

    smelt_chat_write_line(fd, "Welcome. Set nick with /nick <name> and chat. /quit to leave.\n");

    while (g_chat_running) {
        n = smelt_chat_read_line(fd, line, (int)sizeof(line));
        if (n <= 0) {
            break;
        }
        if (line[0] == '\0') {
            continue;
        }

        if (strncmp(line, "/nick ", 6) == 0) {
            snprintf(nick, sizeof(nick), "%.*s", (int)sizeof(nick) - 1, line + 6);
            if (nick[0] == '\0') {
                snprintf(nick, sizeof(nick), "guest%d", fd);
            }
            pthread_mutex_lock(&g_chat_mu);
            snprintf(g_chat_clients[slot].nick, sizeof(g_chat_clients[slot].nick), "%s", nick);
            pthread_mutex_unlock(&g_chat_mu);
            snprintf(out, sizeof(out), "* %s is now known as %s\n", nick, nick);
            smelt_chat_broadcast(out);
            continue;
        }

        if (strcmp(line, "/quit") == 0) {
            break;
        }

        snprintf(out, sizeof(out), "[%s] %s\n", nick, line);
        smelt_chat_broadcast(out);
    }

    snprintf(out, sizeof(out), "* %s left\n", nick);
    smelt_chat_broadcast(out);
    smelt_net_tcp_close(fd);
    smelt_chat_mark_done(slot);
    return 0;
}

static void smelt_chat_signal(int sig) {
    (void)sig;
    g_chat_running = 0;
    if (g_chat_listen_fd >= 0) {
        smelt_net_tcp_close(g_chat_listen_fd);
        g_chat_listen_fd = -1;
    }
}

int smelt_net_chat_server_run(int port, int max_clients) {
    g_chat_running = 1;
    g_chat_max_clients = max_clients;
    g_chat_accepted_clients = 0;
    g_chat_completed_clients = 0;

    signal(SIGINT, smelt_chat_signal);
    signal(SIGTERM, smelt_chat_signal);

    g_chat_listen_fd = smelt_net_tcp_listen(port, 64);
    if (g_chat_listen_fd < 0) {
        return 1;
    }

    while (g_chat_running) {
        int fd;
        int slot;
        smelt_chat_arg* carg;

        if (g_chat_max_clients > 0 && g_chat_accepted_clients >= g_chat_max_clients) {
            break;
        }

        fd = smelt_net_tcp_accept(g_chat_listen_fd);
        if (fd < 0) {
            if (!g_chat_running) {
                break;
            }
            continue;
        }

        slot = smelt_chat_add_client(fd);
        if (slot < 0) {
            smelt_chat_write_line(fd, "server full\n");
            smelt_net_tcp_close(fd);
            continue;
        }

        ++g_chat_accepted_clients;
        carg = (smelt_chat_arg*)malloc(sizeof(smelt_chat_arg));
        if (!carg) {
            smelt_net_tcp_close(fd);
            smelt_chat_mark_done(slot);
            continue;
        }
        carg->slot = slot;
        if (pthread_create(&g_chat_clients[slot].tid, 0, smelt_chat_client_main, carg) != 0) {
            free(carg);
            smelt_net_tcp_close(fd);
            smelt_chat_mark_done(slot);
            continue;
        }
        pthread_detach(g_chat_clients[slot].tid);
    }

    if (g_chat_max_clients > 0) {
        while (g_chat_completed_clients < g_chat_accepted_clients) {
            sleep(1);
        }
    }

    if (g_chat_listen_fd >= 0) {
        smelt_net_tcp_close(g_chat_listen_fd);
        g_chat_listen_fd = -1;
    }
    return 0;
}

int smelt_net_chat_client_headless(const char* host, int port, const char* nick, const char* msg,
                                   int timeout_sec) {
    int fd;
    char carry[2048];
    time_t end_at;

    fd = smelt_net_tcp_connect(host, port);
    if (fd < 0) {
        return 1;
    }

    snprintf(carry, sizeof(carry), "/nick %s\n", nick ? nick : "smelt");
    (void)smelt_net_tcp_write_cstr(fd, carry);
    if (msg && msg[0] != '\0') {
        snprintf(carry, sizeof(carry), "%s\n", msg);
        (void)smelt_net_tcp_write_cstr(fd, carry);
    }

    end_at = time(0) + (timeout_sec > 0 ? timeout_sec : 2);
    while (time(0) < end_at) {
        fd_set rfds;
        struct timeval tv;
        int n;
        char buf[512];

        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        tv.tv_sec = 0;
        tv.tv_usec = 200000;

        if (select(fd + 1, &rfds, 0, 0, &tv) <= 0) {
            continue;
        }
        n = smelt_net_tcp_read(fd, buf, (int)sizeof(buf) - 1);
        if (n <= 0) {
            break;
        }
        buf[n] = '\0';
        fputs(buf, stdout);
        fflush(stdout);
    }

    (void)smelt_net_tcp_write_cstr(fd, "/quit\n");
    smelt_net_tcp_close(fd);
    return 0;
}
