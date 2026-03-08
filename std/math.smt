module math

// ============================================================================
// Smelt Standard Library - Math Module
// Maximum QOL math utilities - Go ain't got shit on this
// ============================================================================

// ----------------------------------------------------------------------------
// Constants
// ----------------------------------------------------------------------------
const PI = 3.14159265358979323846
const E  = 2.71828182845904523536
const PHI = 1.61803398874989484820  // Golden ratio
const SQRT2 = 1.41421356237309504880
const SQRT3 = 1.73205080756887729352

// ----------------------------------------------------------------------------
// Basic Math (extern from C math.h)
// ----------------------------------------------------------------------------
extern "math.h" {
    f64 sin(f64 x)
    f64 cos(f64 x)
    f64 tan(f64 x)
    f64 asin(f64 x)
    f64 acos(f64 x)
    f64 atan(f64 x)
    f64 atan2(f64 y, f64 x)
    f64 sinh(f64 x)
    f64 cosh(f64 x)
    f64 tanh(f64 x)
    f64 exp(f64 x)
    f64 log(f64 x)
    f64 log10(f64 x)
    f64 pow(f64 base, f64 exp)
    f64 sqrt(f64 x)
    f64 cbrt(f64 x)
    f64 ceil(f64 x)
    f64 floor(f64 x)
    f64 round(f64 x)
    f64 abs(f64 x)
    f64 fmod(f64 x, f64 y)
}

// ----------------------------------------------------------------------------
// Integer Math
// ----------------------------------------------------------------------------
int clamp(int v, int lo, int hi) {
    if v < lo { return lo }
    if v > hi { return hi }
    return v
}

int min(int a, int b) {
    if a < b { return a }
    return b
}

int max(int a, int b) {
    if a > b { return a }
    return b
}

int abs_int(int x) {
    if x < 0 { return -x }
    return x
}

int sign(int x) {
    if x < 0 { return -1 }
    if x > 0 { return 1 }
    return 0
}

// ----------------------------------------------------------------------------
// Float Math
// ----------------------------------------------------------------------------
f64 lerp(f64 a, f64 b, f64 t) {
    return a + (b - a) * t
}

f64 clampf(f64 v, f64 lo, f64 hi) {
    if v < lo { return lo }
    if v > hi { return hi }
    return v
}

f64 minf(f64 a, f64 b) {
    if a < b { return a }
    return b
}

f64 maxf(f64 a, f64 b) {
    if a > b { return a }
    return b
}

f64 absf(f64 x) {
    if x < 0.0 { return -x }
    return x
}

f64 signf(f64 x) {
    if x < 0.0 { return -1.0 }
    if x > 0.0 { return 1.0 }
    return 0.0
}

// ----------------------------------------------------------------------------
// Vector2 Operations
// ----------------------------------------------------------------------------
instance Vec2 {
    f64 x
    f64 y

    Vec2 new(f64 x, f64 y) {
        self.x = x
        self.y = y
    }

    Vec2 zero() {
        return Vec2.new(0.0, 0.0)
    }

    Vec2 one() {
        return Vec2.new(1.0, 1.0)
    }

    f64 length(self) {
        return sqrt(self.x * self.x + self.y * self.y)
    }

    f64 length_sq(self) {
        return self.x * self.x + self.y * self.y
    }

    f64 distance(self, Vec2 other) {
        dx = other.x - self.x
        dy = other.y - self.y
        return sqrt(dx * dx + dy * dy)
    }

    Vec2 normalize(self) {
        len = self.length()
        if len == 0.0 { return Vec2.zero() }
        return Vec2.new(self.x / len, self.y / len)
    }

    f64 dot(self, Vec2 other) {
        return self.x * other.x + self.y * other.y
    }

    f64 cross(self, Vec2 other) {
        return self.x * other.y - self.y * other.x
    }

    Vec2 lerp(self, Vec2 other, f64 t) {
        return Vec2.new(
            lerp(self.x, other.x, t),
            lerp(self.y, other.y, t)
        )
    }

    Vec2 +(self, Vec2 other) {
        return Vec2.new(self.x + other.x, self.y + other.y)
    }

    Vec2 -(self, Vec2 other) {
        return Vec2.new(self.x - other.x, self.y - other.y)
    }

    Vec2 *(self, f64 scalar) {
        return Vec2.new(self.x * scalar, self.y * scalar)
    }

    Vec2 /(self, f64 scalar) {
        return Vec2.new(self.x / scalar, self.y / scalar)
    }

    bool ==(self, Vec2 other) {
        return self.x == other.x and self.y == other.y
    }
}

// ----------------------------------------------------------------------------
// Vector3 Operations
// ----------------------------------------------------------------------------
instance Vec3 {
    f64 x
    f64 y
    f64 z

    Vec3 new(f64 x, f64 y, f64 z) {
        self.x = x
        self.y = y
        self.z = z
    }

    Vec3 zero() {
        return Vec3.new(0.0, 0.0, 0.0)
    }

    Vec3 one() {
        return Vec3.new(1.0, 1.0, 1.0)
    }

    f64 length(self) {
        return sqrt(self.x * self.x + self.y * self.y + self.z * self.z)
    }

    f64 length_sq(self) {
        return self.x * self.x + self.y * self.y + self.z * self.z
    }

    Vec3 normalize(self) {
        len = self.length()
        if len == 0.0 { return Vec3.zero() }
        return Vec3.new(self.x / len, self.y / len, self.z / len)
    }

    f64 dot(self, Vec3 other) {
        return self.x * other.x + self.y * other.y + self.z * other.z
    }

    Vec3 cross(self, Vec3 other) {
        return Vec3.new(
            self.y * other.z - self.z * other.y,
            self.z * other.x - self.x * other.z,
            self.x * other.y - self.y * other.x
        )
    }

    Vec3 +(self, Vec3 other) {
        return Vec3.new(self.x + other.x, self.y + other.y, self.z + other.z)
    }

    Vec3 -(self, Vec3 other) {
        return Vec3.new(self.x - other.x, self.y - other.y, self.z - other.z)
    }

    Vec3 *(self, f64 scalar) {
        return Vec3.new(self.x * scalar, self.y * scalar, self.z * scalar)
    }

    Vec3 /(self, f64 scalar) {
        return Vec3.new(self.x / scalar, self.y / scalar, self.z / scalar)
    }

    bool ==(self, Vec3 other) {
        return self.x == other.x and self.y == other.y and self.z == other.z
    }
}

// ----------------------------------------------------------------------------
// Matrix3x3 (for 2D transforms)
// ----------------------------------------------------------------------------
instance Mat3 {
    f64 m00, f64 m01, f64 m02
    f64 m10, f64 m11, f64 m12
    f64 m20, f64 m21, f64 m22

    Mat3 identity() {
        self.m00 = 1.0; self.m01 = 0.0; self.m02 = 0.0
        self.m10 = 0.0; self.m11 = 1.0; self.m12 = 0.0
        self.m20 = 0.0; self.m21 = 0.0; self.m22 = 1.0
    }

    Mat3 translation(f64 tx, f64 ty) {
        self.m00 = 1.0; self.m01 = 0.0; self.m02 = tx
        self.m10 = 0.0; self.m11 = 1.0; self.m12 = ty
        self.m20 = 0.0; self.m21 = 0.0; self.m22 = 1.0
    }

    Mat3 scale(f64 sx, f64 sy) {
        self.m00 = sx;  self.m01 = 0.0; self.m02 = 0.0
        self.m10 = 0.0; self.m11 = sy;  self.m12 = 0.0
        self.m20 = 0.0; self.m21 = 0.0; self.m22 = 1.0
    }

    Mat3 rotation(f64 angle) {
        c = cos(angle)
        s = sin(angle)
        self.m00 = c;   self.m01 = -s;  self.m02 = 0.0
        self.m10 = s;   self.m11 = c;   self.m12 = 0.0
        self.m20 = 0.0; self.m21 = 0.0; self.m22 = 1.0
    }

    Vec2 transform(self, Vec2 v) {
        x = self.m00 * v.x + self.m01 * v.y + self.m02
        y = self.m10 * v.x + self.m11 * v.y + self.m12
        return Vec2.new(x, y)
    }
}

// ----------------------------------------------------------------------------
// Random Number Generation
// ----------------------------------------------------------------------------
instance Random {
    int seed

    Random new(int seed) {
        self.seed = seed
    }

    // Linear congruential generator
    int next(self) {
        self.seed = (self.seed * 1103515245 + 12345) % 2147483647
        return self.seed
    }

    // Random int in range [min, max]
    int range(self, int min, int max) {
        return min + (self.next() % (max - min + 1))
    }

    // Random float in range [0.0, 1.0)
    f64 float(self) {
        return self.next()  / 2147483647 
    }

    // Random float in range [min, max)
    f64 rangef(self, f64 min, f64 max) {
        return min + self.float() * (max - min)
    }

    // Random boolean
    bool bool(self) {
        return (self.next() % 2) == 1
    }
}

// Global random instance (seeded with time-based value)
Random rng = Random.new(42)

int rand() {
    return rng.next()
}

int rand_range(int min, int max) {
    return rng.range(min, max)
}

f64 randf() {
    return rng.float()
}

f64 randf_range(f64 min, f64 max) {
    return rng.rangef(min, max)
}

// ----------------------------------------------------------------------------
// Statistics
// ----------------------------------------------------------------------------
f64 mean(f64[] values) {
    if values.len() == 0 { return 0.0 }
    sum = 0.0
    for i in 0..values.len() {
        sum = sum + v
    }
    return sum / values.len() 
}

f64 variance(f64[] values) {
    if values.len() == 0 { return 0.0 }
    m = mean(values)
    sum_sq = 0.0
    for i in 0..values.len() {
        diff = v - m
        sum_sq = sum_sq + diff * diff
    }
    return sum_sq / values.len() 
}

f64 stddev(f64[] values) {
    return sqrt(variance(values))
}

// ----------------------------------------------------------------------------
// Angle Conversions
// ----------------------------------------------------------------------------
f64 deg_to_rad(f64 degrees) {
    return degrees * PI / 180.0
}

f64 rad_to_deg(f64 radians) {
    return radians * 180.0 / PI
}

// ----------------------------------------------------------------------------
// Interpolation Functions
// ----------------------------------------------------------------------------
f64 smoothstep(f64 edge0, f64 edge1, f64 x) {
    t = clampf((x - edge0) / (edge1 - edge0), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)
}

f64 smootherstep(f64 edge0, f64 edge1, f64 x) {
    t = clampf((x - edge0) / (edge1 - edge0), 0.0, 1.0)
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0)
}

f64 ease_in_quad(f64 t) {
    return t * t
}

f64 ease_out_quad(f64 t) {
    return t * (2.0 - t)
}

f64 ease_in_out_quad(f64 t) {
    if t < 0.5 {
        return 2.0 * t * t
    }
    return -1.0 + (4.0 - 2.0 * t) * t
}
