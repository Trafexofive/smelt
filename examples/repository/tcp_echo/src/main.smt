module main

import shell

args {
    int port = 19090
    bool verbose = true
    bool run_native = false
}

int main() {
    if args.run_native {
        cmd = "./build/tcp_server {args.port}"
        return shell.exec(cmd)
    }

    if args.verbose {
        print("tcp_echo native server command: ./build/tcp_server {args.port}")
        print("or: make run-server PORT={args.port}")
    }
    return 0
}
