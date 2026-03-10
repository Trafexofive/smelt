#include "smelt_runtime.h"

int smelt_math_clamp_i32(int v, int lo, int hi) {
    if (v < lo) {
        return lo;
    }
    if (v > hi) {
        return hi;
    }
    return v;
}

double smelt_math_lerp_f64(double a, double b, double t) {
    return a + ((b - a) * t);
}
