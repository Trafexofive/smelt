module math

int clamp(int v, int lo, int hi) {
    if v < lo { return lo }
    if v > hi { return hi }
    return v
}

f64 lerp(f64 a, f64 b, f64 t) {
    return a + (b - a) * t
}
