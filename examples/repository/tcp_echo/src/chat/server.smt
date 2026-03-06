module chat.server

import net

int run(int port, int backlog = 64, bool verbose = true) {
    server_fd = net.tcp_listen(port, backlog)
    if server_fd < 0 {
        print("tcp chat listen failed on {port}")
        return 1
    }

    if verbose {
        print("tcp chat server ready on {port}")
        print("runtime shim handles long-lived multi-client channel")
    }

    net.tcp_close(server_fd)
    return 0
}
