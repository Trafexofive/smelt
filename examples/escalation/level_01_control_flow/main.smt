module main

int main() {
    total = 0

    for i = 0; i < 10; i++ {
        total = total + i
    }

    while total > 0 {
        total--
    }

    match 2 {
        0    => print("zero")
        1, 2 => print("one/two")
        _    => print("other")
    }

    return 0
}
