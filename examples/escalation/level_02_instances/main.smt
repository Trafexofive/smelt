module main

// Level 2: Instances - structs, methods, constructors
// Tests: instance declaration, constructors, methods with self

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

    f32 dot(self, Vec2 other) {
        return self.x * other.x + self.y * other.y
    }

    f32 scale_x(self, f32 factor) {
        return self.x * factor
    }

    f32 scale_y(self, f32 factor) {
        return self.y * factor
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

    f32 area(self) {
        return self.width * self.height
    }

    f32 perimeter(self) {
        return 2.0 * (self.width + self.height)
    }
}

int main() {
    print("=== Level 2: Instances ===")
    
    // Vec2 construction and basic methods
    v1 = Vec2.new(3.0, 4.0)
    v2 = Vec2.new(1.0, 2.0)
    
    print("v1.length() =")
    print(v1.length())
    
    print("v1.dot(v2) =")
    print(v1.dot(v2))
    
    print("v1.scale_x(2.0) =")
    print(v1.scale_x(2.0))
    
    print("v1.scale_y(2.0) =")
    print(v1.scale_y(2.0))
    
    // Rect operations
    r = Rect.new(0.0, 0.0, 10.0, 5.0)
    print("rect.area() =")
    print(r.area())
    print("rect.perimeter() =")
    print(r.perimeter())
    
    return 0
}
