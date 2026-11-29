// Microbenchmark controls. Both use the same scalar float ABI as fast_erff.
float control_identity(float x) {
    return x;
}

float control_zero(float x) {
    (void)x;
    return 0.0f;
}
