module main

import app.server

args {
    str host = "127.0.0.1"
    int port = 18081
    bool verbose = true
}

int main() {
    msg = app.server.status_line(args.host, args.port, args.verbose)
    print(msg)
    return 0
}
