module net

extern "smelt_net.h" {
    int smelt_net_tcp_echo_server_once(int port)
    int smelt_net_tcp_echo_client_once(str host, int port, str msg)
}

int tcp_echo_server_once(int port) {
    return smelt_net_tcp_echo_server_once(port)
}

int tcp_echo_client_once(str host, int port, str msg) {
    return smelt_net_tcp_echo_client_once(host, port, msg)
}
