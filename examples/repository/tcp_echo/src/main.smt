module main

args {
    int port = 19090
    bool verbose = true
}

int main() {
    if args.verbose {
        print("tcp_echo native server can run on port {args.port}")
    }
    return 0
}
