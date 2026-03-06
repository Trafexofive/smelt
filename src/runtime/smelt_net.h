#ifndef SMELT_RUNTIME_NET_H
#define SMELT_RUNTIME_NET_H

#ifdef __cplusplus
extern "C" {
#endif

/* Primitive TCP operations used by std/net and native examples. */
int smelt_net_tcp_listen(int port, int backlog);
int smelt_net_tcp_accept(int server_fd);
int smelt_net_tcp_connect(const char* host, int port);
int smelt_net_tcp_read(int fd, char* buf, int max_bytes);
int smelt_net_tcp_write(int fd, const char* buf, int len);
int smelt_net_tcp_write_cstr(int fd, const char* s);
int smelt_net_tcp_write_line(int fd, const char* s);
int smelt_net_tcp_read_line(int fd, char* buf, int max_bytes);
int smelt_net_tcp_wait_readable(int fd, int timeout_ms);
void smelt_net_tcp_close(int fd);

/* Compatibility helpers kept for existing tests/examples. */
int smelt_net_tcp_echo_server_once(int port);
int smelt_net_tcp_echo_client_once(const char* host, int port, const char* msg);

#ifdef __cplusplus
}
#endif

#endif
