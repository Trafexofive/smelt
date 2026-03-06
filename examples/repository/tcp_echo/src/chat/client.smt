module chat.client

import net
import protocol

int run_headless(str host, int port, str nick, str msg, int timeout = 2, bool verbose = true) {
    fd = net.tcp_connect(host, port)
    if fd < 0 {
        print("tcp chat connect failed: {host}:{port}")
        return 1
    }

    net.tcp_write_line(fd, protocol.nick_line(nick))
    if msg != "" {
        net.tcp_write_line(fd, protocol.say_line(msg))
    }

    if verbose {
        print("sent chat payload as {nick}")
    }

    net.tcp_write_line(fd, protocol.quit_line())
    net.tcp_close(fd)

    if timeout > 0 {
        return 0
    }
    return 0
}
