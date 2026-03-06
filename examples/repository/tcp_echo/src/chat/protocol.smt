module chat.protocol

str server_banner() {
    return "Welcome to #smelt"
}

str nick_line(str nick) {
    return "/nick " + nick
}

str say_line(str msg) {
    return msg
}

str quit_line() {
    return "/quit"
}

str chat_line(str nick, str msg) {
    return "[" + nick + "] " + msg
}

str leave_line(str nick) {
    return "* " + nick + " left"
}

str rename_line(str nick) {
    return "* " + nick + " renamed"
}
