module http

extern "smelt_http.h" {
    int smelt_http_listen(int port, int backlog)
    int smelt_http_accept(int server_fd)
    int smelt_http_write_text(int client_fd, int status_code, str status_text, str body)
    int smelt_http_read_request(int client_fd, *byte buf, int max_bytes)
    int smelt_http_read_request_line(int client_fd, *byte method, int method_cap, *byte path, int path_cap)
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

int read_request(int client_fd, *byte buf, int max_bytes) {
    return smelt_http_read_request(client_fd, buf, max_bytes)
}

int read_request_line(int client_fd, *byte method, int method_cap, *byte path, int path_cap) {
    return smelt_http_read_request_line(client_fd, method, method_cap, path, path_cap)
}

void close(int fd) {
    smelt_http_close(fd)
}
