module main

comptime {
    WIDTH  = 64
    HEIGHT = 64
    AREA   = WIDTH * HEIGHT
}

int main() {
    print("area={AREA}")
    return 0
}
