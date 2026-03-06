module http

extern "smelt_http.h" {
    int smelt_http_listen(int port, int backlog)
    int smelt_http_accept(int server_fd)
    int smelt_http_write_text(int client_fd, int status_code, str status_text, str body)
    int smelt_http_read_request(int client_fd, *byte buf, int max_bytes)
    void smelt_http_close(int fd)
}

int listen(int port, int backlog = 16) {
    return smelt_http_listen(port, backlog)
}

int accept(int server_fd) {
    return smelt_http_accept(server_fd)
}

int write_text(int client_fd, int status_code, str status_text, str body) {
    return smelt_http_write_text(client_fd, status_code, status_text, body)
}

void close(int fd) {
    smelt_http_close(fd)
}
