module chat.protocol

str nick_line(str nick) {
    return "/nick " + nick + "\n"
}

str say_line(str msg) {
    return msg + "\n"
}

str quit_line() {
    return "/quit\n"
}
