module main

import chat.server
import chat.client

args {
    str mode = "server"      // server | client
    str host = "127.0.0.1"
    int port = 19090
    str nick = "smelt"
    str msg  = "hello from smelt"
    bool verbose = true
}

int main() {
    if args.mode == "server" {
        return chat.server.run(args.port, 64, args.verbose)
    }

    if args.mode == "client" {
        return chat.client.run_headless(args.host, args.port, args.nick, args.msg, args.verbose)
    }

    print("invalid mode: {args.mode}")
    return 1
}
