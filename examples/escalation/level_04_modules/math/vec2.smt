module math.vec2

instance Vec2 {
    f32 x
    f32 y

    Vec2 new(f32 x, f32 y) {
        self.x = x
        self.y = y
    }

    Vec2 +(self, Vec2 other) {
        return Vec2.new(self.x + other.x, self.y + other.y)
    }
}
