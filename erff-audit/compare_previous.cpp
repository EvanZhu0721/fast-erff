// Direct before/after timing using the sampling loops in the locked verifier.
#define main locked_verifier_main
#include "../verify_erff.cpp"
#undef main
int main() {
    auto before = verify::load("build/previous.dll","fast_erff");
    auto after = verify::load("build/candidate.dll","fast_erff");
    return run_benchmark(before,after);
}
