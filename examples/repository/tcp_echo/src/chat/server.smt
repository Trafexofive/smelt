module chat.server

import net

int run(int port, int max_clients = 0, bool verbose = true) {
    if verbose {
        print("tcp chat server binding on {port}")
    }
    return net.chat_server_run(port, max_clients)
}
