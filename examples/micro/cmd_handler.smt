module main

import string

int main() {
    print("cmd_handler demo starting")

    if string.contains("/echo hello from smelt", "/echo ") {
        print("cmd_handler: echo -> /echo hello from smelt")
    }
    if string.eq("/echo hello from smelt", "/exit") {
        print("cmd_handler: exiting on /exit")
    }
    if !string.contains("/echo hello from smelt", "/echo ") and !string.eq("/echo hello from smelt", "/exit") {
        print("cmd_handler: unknown command '/echo hello from smelt'")
    }

    if string.contains("/echo we can echo twice", "/echo ") {
        print("cmd_handler: echo -> /echo we can echo twice")
    }
    if string.eq("/echo we can echo twice", "/exit") {
        print("cmd_handler: exiting on /exit")
    }
    if !string.contains("/echo we can echo twice", "/echo ") and !string.eq("/echo we can echo twice", "/exit") {
        print("cmd_handler: unknown command '/echo we can echo twice'")
    }

    if string.contains("/unknown foo", "/echo ") {
        print("cmd_handler: echo -> /unknown foo")
    }
    if string.eq("/unknown foo", "/exit") {
        print("cmd_handler: exiting on /exit")
    }
    if !string.contains("/unknown foo", "/echo ") and !string.eq("/unknown foo", "/exit") {
        print("cmd_handler: unknown command '/unknown foo'")
    }

    if string.contains("/exit", "/echo ") {
        print("cmd_handler: echo -> /exit")
    }
    if string.eq("/exit", "/exit") {
        print("cmd_handler: exiting on /exit")
    }
    if !string.contains("/exit", "/echo ") and !string.eq("/exit", "/exit") {
        print("cmd_handler: unknown command '/exit'")
    }

    print("cmd_handler demo done")
    return 0
}
