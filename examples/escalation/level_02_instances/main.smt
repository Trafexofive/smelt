module main

// Level 2: Instances - structs, methods, constructors, operator overloading
// Tests: instance declaration, constructors, methods with self, operator overloading
// Updated with builtin functions

instance Vec2 {
    f32 x
    f32 y

    Vec2 new(f32 x, f32 y) {
        self.x = x
        self.y = y
    }

    f32 length(Vec2 self) {
        return self.x * self.x + self.y * self.y
    }

    f32 dot(Vec2 self, Vec2 other) {
        return self.x * other.x + self.y * other.y
    }

    // Operator overloading
    Vec2 +(Vec2 self, Vec2 other) {
        return Vec2.new(self.x + other.x, self.y + other.y)
    }

    Vec2 -(Vec2 self, Vec2 other) {
        return Vec2.new(self.x - other.x, self.y - other.y)
    }

    Vec2 scale(Vec2 self, f32 scalar) {
        return Vec2.new(self.x * scalar, self.y * scalar)
    }

    bool ==(Vec2 self, Vec2 other) {
        return self.x == other.x and self.y == other.y
    }
}

instance Rect {
    f32 x
    f32 y
    f32 width
    f32 height

    Rect new(f32 x, f32 y, f32 w, f32 h) {
        self.x = x
        self.y = y
        self.width = w
        self.height = h
    }

    f32 area(Rect self) {
        return self.width * self.height
    }

    f32 perimeter(Rect self) {
        return 2.0 * (self.width + self.height)
    }

    bool contains(Rect self, f32 px, f32 py) {
        return px >= self.x and px <= self.x + self.width and
               py >= self.y and py <= self.y + self.height
    }
}

int main() {
    print("=== Level 2: Instances ===")

    // Vec2 construction and methods
    v1 = Vec2.new(3.0, 4.0)
    v2 = Vec2.new(1.0, 2.0)
    
    print("v1 = ({v1.x}, {v1.y})")
    print("v2 = ({v2.x}, {v2.y})")
    print("v1.length() = {v1.length()}")
    print("v1.dot(v2) = {v1.dot(v2)}")

    // Operator overloading
    v3 = v1 + v2
    print("v1 + v2 = ({v3.x}, {v3.y})")
    
    v4 = v1 - v2
    print("v1 - v2 = ({v4.x}, {v4.y})")
    
    v5 = v1.scale(2.0)
    print("v1.scale(2.0) = ({v5.x}, {v5.y})")

    // Equality
    v6 = Vec2.new(3.0, 4.0)
    same = v1 == v6
    print("v1 == v6 = {same}")

    // Rect operations
    rect = Rect.new(0.0, 0.0, 100.0, 50.0)
    print("rect.area() = {rect.area()}")
    print("rect.perimeter() = {rect.perimeter()}")
    
    // Test contains with builtin
    inside = rect.contains(50.0, 25.0)
    outside = rect.contains(150.0, 75.0)
    print("rect.contains(50, 25) = {inside}")
    print("rect.contains(150, 75) = {outside}")

    // String representation test with builtins
    desc = "Vec2 instance"
    needle = "Vec2"
    print("len(desc) = {len(desc)}")
    print("contains(desc, needle) = {contains(desc, needle)}")
    print("substr(desc, 0, 4) = {substr(desc, 0, 4)}")

    return 0
}
