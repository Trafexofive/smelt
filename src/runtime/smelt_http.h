#ifndef SMELT_RUNTIME_HTTP_H
#define SMELT_RUNTIME_HTTP_H

#ifdef __cplusplus
extern "C" {
#endif

/* Create/listen TCP socket on INADDR_ANY:port. Returns fd or -1. */
int smelt_http_listen(int port, int backlog);

/* Accept one connection. Returns client fd or -1. */
int smelt_http_accept(int server_fd);

/* Write a simple HTTP text response. Returns 0 or -1. */
int smelt_http_write_text(int client_fd, int status_code, const char* status_text, const char* body);

/* Read up to max_bytes from client. Returns bytes read or -1. */
int smelt_http_read_request(int client_fd, char* buf, int max_bytes);
int smelt_http_read_request_line(int client_fd, char* method, int method_cap, char* path, int path_cap);

/* Close a socket fd. */
void smelt_http_close(int fd);

#ifdef __cplusplus
}
#endif

#endif
