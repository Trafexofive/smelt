module net

extern "smelt_net.h" {
    int smelt_net_tcp_listen(int port, int backlog)
    int smelt_net_tcp_accept(int server_fd)
    int smelt_net_tcp_connect(str host, int port)
    int smelt_net_tcp_read(int fd, *byte buf, int max_bytes)
    int smelt_net_tcp_write(int fd, *byte buf, int len)
    int smelt_net_tcp_write_cstr(int fd, str s)
    int smelt_net_tcp_write_line(int fd, str s)
    int smelt_net_tcp_read_line(int fd, *byte buf, int max_bytes)
    int smelt_net_tcp_wait_readable(int fd, int timeout_ms)
    void smelt_net_tcp_close(int fd)

    int smelt_net_tcp_echo_server_once(int port)
    int smelt_net_tcp_echo_client_once(str host, int port, str msg)
}

int tcp_listen(int port, int backlog = 16) {
    return smelt_net_tcp_listen(port, backlog)
}

int tcp_accept(int server_fd) {
    return smelt_net_tcp_accept(server_fd)
}

int tcp_connect(str host, int port) {
    return smelt_net_tcp_connect(host, port)
}

int tcp_read(int fd, *byte buf, int max_bytes) {
    return smelt_net_tcp_read(fd, buf, max_bytes)
}

int tcp_write(int fd, *byte buf, int len) {
    return smelt_net_tcp_write(fd, buf, len)
}

int tcp_write_str(int fd, str s) {
    return smelt_net_tcp_write_cstr(fd, s)
}

int tcp_write_line(int fd, str s) {
    return smelt_net_tcp_write_line(fd, s)
}

int tcp_read_line(int fd, *byte buf, int max_bytes) {
    return smelt_net_tcp_read_line(fd, buf, max_bytes)
}

int tcp_wait_readable(int fd, int timeout_ms) {
    return smelt_net_tcp_wait_readable(fd, timeout_ms)
}

void tcp_close(int fd) {
    smelt_net_tcp_close(fd)
}

int tcp_echo_server_once(int port) {
    return smelt_net_tcp_echo_server_once(port)
}

int tcp_echo_client_once(str host, int port, str msg) {
    return smelt_net_tcp_echo_client_once(host, port, msg)
}
