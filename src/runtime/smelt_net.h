#ifndef SMELT_RUNTIME_NET_H
#define SMELT_RUNTIME_NET_H

#ifdef __cplusplus
extern "C" {
#endif

/* One-shot TCP echo server. Accepts one client, echoes one read, then exits. */
int smelt_net_tcp_echo_server_once(int port);

/* One-shot TCP echo client. Sends msg, prints echoed payload to stdout, then exits. */
int smelt_net_tcp_echo_client_once(const char* host, int port, const char* msg);

#ifdef __cplusplus
}
#endif

#endif
