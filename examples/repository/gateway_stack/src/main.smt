module main

import gateway.service

args {
    str mode = "edge"
    str host = "127.0.0.1"
    int port = 18081
    bool verbose = true
}

int main() {
    return gateway.service.run(args.mode, args.host, args.port, args.verbose)
}
