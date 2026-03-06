module main

instance Vec2 {
    f32 x
    f32 y

    Vec2 new(f32 x, f32 y) {
        self.x = x
        self.y = y
    }

    f32 len(self) {
        return self.x * self.x + self.y * self.y
    }
}

int main() {
    v = Vec2.new(3.0, 4.0)
    print(v.len())
    return 0
}
