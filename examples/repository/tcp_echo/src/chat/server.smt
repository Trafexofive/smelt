module chat.server

import net
import protocol

str route_line(str nick, str line) {
    if line == "/quit" {
        return protocol.leave_line(nick)
    }
    if line.contains("/nick ") {
        return protocol.rename_line(nick)
    }
    return protocol.chat_line(nick, line)
}

int run(int port, int max_clients = 0, bool verbose = true) {
    server_fd = net.tcp_listen(port, 64)
    if server_fd < 0 {
        print("tcp chat listen failed on {port}")
        return 1
    }

    if verbose {
        print("tcp chat server listening on {port}")
    }

    accepted = 0
    while true {
        if max_clients > 0 and accepted >= max_clients {
            break
        }

        client_fd = net.tcp_accept(server_fd)
        if client_fd < 0 {
            continue
        }

        net.tcp_write_line(client_fd, protocol.server_banner())
        net.tcp_write_line(client_fd, route_line("guest", "server-ready"))
        net.tcp_close(client_fd)
        accepted++
    }

    net.tcp_close(server_fd)
    return 0
}
