module chat.protocol

str server_banner() {
    return "Welcome to #smelt\n"
}

str nick_line(str nick) {
    return "/nick " + nick + "\n"
}

str say_line(str msg) {
    return msg + "\n"
}

str quit_line() {
    return "/quit\n"
}

str chat_line(str nick, str msg) {
    return "[" + nick + "] " + msg + "\n"
}

str leave_line(str nick) {
    return "* " + nick + " left\n"
}

str rename_line(str nick) {
    return "* " + nick + " renamed\n"
}
