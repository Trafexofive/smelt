module mylib

extern "testlib.h" {
    int add(int a, int b)
    int subtract(int a, int b)
    f32 multiply(f32 a, f32 b)
    f64 divide(f64 a, f64 b)
    str greet(str name)
}
