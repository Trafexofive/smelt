module main

import cmd.*

args {
    str command = "echo cli_toolkit"
    bool verbose = true
}

int main() {
    if args.verbose {
        print("cli_toolkit: verbose")
    }

    code = run_command(args.command)
    print("exit code = {code}")
    return 0
}
