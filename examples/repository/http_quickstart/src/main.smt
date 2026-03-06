module main

import app.server

args {
    str host    = "127.0.0.1"
    int port    = 8080
    bool verbose = true
}

int main() {
    banner = app.server.banner(args.host, args.port, args.verbose)
    print(banner)
    return 0
}
