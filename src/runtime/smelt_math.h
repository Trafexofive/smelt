#ifndef SMELT_RUNTIME_MATH_H
#define SMELT_RUNTIME_MATH_H

#ifdef __cplusplus
extern "C" {
#endif

int smelt_math_clamp_i32(int v, int lo, int hi);
double smelt_math_lerp_f64(double a, double b, double t);

#ifdef __cplusplus
}
#endif

#endif
