module chat.client

import net
import protocol

int run_headless(str host, int port, str nick, str msg, bool verbose = true) {
    fd = net.tcp_connect(host, port)
    if fd < 0 {
        print("tcp chat connect failed: {host}:{port}")
        return 1
    }

    net.tcp_write_str(fd, protocol.nick_line(nick))
    if msg != "" {
        net.tcp_write_str(fd, protocol.say_line(msg))
    }
    net.tcp_write_str(fd, protocol.quit_line())

    if verbose {
        print("headless chat payload sent as {nick}")
    }

    net.tcp_close(fd)
    return 0
}
