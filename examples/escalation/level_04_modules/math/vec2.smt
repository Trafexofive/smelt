module math.vec2

instance Vec2 {
    f32 x
    f32 y

    Vec2 new(f32 x, f32 y) {
        self.x = x
        self.y = y
    }

    f32 length(self) {
        return self.x * self.x + self.y * self.y
    }
}
