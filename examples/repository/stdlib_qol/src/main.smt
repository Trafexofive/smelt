module main

import shell
import client
import string
import utils
import os

args {
    bool verbose = true
}

int main() {
    if args.verbose {
        print("stdlib_qol demo")
    }

    n = utils.parse_int("42")
    pi = utils.parse_f64("3.14")
    ok = string.contains("smelt-tools", "tools")
    same = string.eq("a", "a")
    path = os.env("PATH")

    print("n={n} pi={pi} ok={ok} same={same}")
    if path != null {
        print("PATH present")
        print("PATH={path}")
    }

    shell.exec("echo stdlib_qol shell ok")
    client.get("https://example.com", false)
    return 0
}
