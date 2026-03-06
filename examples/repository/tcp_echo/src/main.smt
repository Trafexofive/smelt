module main

args {
    str  host    = "127.0.0.1"
    int  port    = 9000
    bool verbose = false
}

int main() {
    if args.verbose {
        print("starting tcp_echo on {args.host}:{args.port}")
    }
    return 0
}
