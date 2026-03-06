module main

int main() {
    channel<int> ch = channel.new(16)

    thread.spawn((void) -> {
        ch.send(42)
    })

    got = ch.recv()
    int? maybe = ch.try_recv()
    print(got)
    ch.close()
    return 0
}
