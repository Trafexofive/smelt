module main

import net

args {
    str mode = "server"      // server | client
    str host = "127.0.0.1"
    int port = 19090
    str msg  = "ping from tcp_echo"
    bool verbose = true
}

int main() {
    if args.mode == "server" {
        if args.verbose {
            print("tcp_echo server listening on {args.port}")
        }
        return net.tcp_echo_server_once(args.port)
    }

    if args.mode == "client" {
        if args.verbose {
            print("tcp_echo client -> {args.host}:{args.port}")
        }
        return net.tcp_echo_client_once(args.host, args.port, args.msg)
    }

    print("invalid mode: {args.mode}")
    return 1
}
