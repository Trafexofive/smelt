module channel

extern "smelt_channel.h" {
    any smelt_channel_new(int cap)
    int smelt_channel_send(any ch, any val)
    any smelt_channel_recv(any ch)
    int smelt_channel_try_recv(any ch, any out)
    void smelt_channel_close(any ch)
    void smelt_channel_free(any ch)
}

any new(int cap) {
    return smelt_channel_new(cap)
}

int send(any ch, any val) {
    return smelt_channel_send(ch, val)
}

any recv(any ch) {
    return smelt_channel_recv(ch)
}

int try_recv(any ch, any out) {
    return smelt_channel_try_recv(ch, out)
}

void close(any ch) {
    smelt_channel_close(ch)
}

void free(any ch) {
    smelt_channel_free(ch)
}
