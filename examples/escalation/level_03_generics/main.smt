module main

instance Box<T> {
    T value

    Box<T> new(T value) {
        self.value = value
    }

    T get(self) {
        return self.value
    }
}

T max<T>(T a, T b) {
    if a > b { return a }
    return b
}

int main() {
    b = Box<int>.new(42)
    print(b.get())
    return 0
}
