module chat.client

import net

int run_headless(str host, int port, str nick, str msg, int timeout = 2, bool verbose = true) {
    if verbose {
        print("tcp chat client binding -> {host}:{port} as {nick}")
    }
    return net.chat_client_headless(host, port, nick, msg, timeout)
}
