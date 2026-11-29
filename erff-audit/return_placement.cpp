// Windows x64 diagnostic. The assembly controls measure scalar call overhead.
#ifdef BUILD_RETURN_CONTROLS
asm(".text\n"
    ".irp offset,0,8,16,24,32,40,48,56\n"
    ".balign 64\n"
    ".fill \\offset,1,0x90\n"
    ".globl ret_\\offset\n"
    "ret_\\offset: ret\n"
    ".endr\n");
#else
#define main verifier_main
#include "../verify_erff.cpp"
#undef main

int main(int argc, char **argv) {
    using namespace erff_bench;
    if (argc != 2) return 2;
    const unsigned round = std::strtoul(argv[1], nullptr, 10);
    Pin pin;
    if (pin.cpu < 0 || std::fesetround(FE_TONEAREST)) return 2;
    _mm_setcsr(_mm_getcsr() & ~((1u << 15) | (1u << 6)));
    auto current = verify::load("controls.dll", "fast_erff");

    LARGE_INTEGER begin, end, frequency;
    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&begin);
    uint64_t first = timestamp();
    Sleep(40);
    uint64_t last = timestamp();
    QueryPerformanceCounter(&end);
    double tsc_ghz = double(last - first) * frequency.QuadPart / (end.QuadPart - begin.QuadPart) * 1e-9;
    std::printf("round=%u logical_cpu=%d tsc_GHz=%.4f\n", round, pin.cpu, tsc_ghz);

    // Use the original out-of-line timing loop for every target address.
    decltype(&sample) volatile dispatch = &sample;
    auto measure = dispatch;
    for (unsigned j = 0; j < 8; ++j) {
        unsigned offset = 8 * ((3 * j + round) % 8);
        char name[32];
        std::snprintf(name, sizeof(name), "ret_%u", offset);
        auto identity = verify::load("controls.dll", name);
        if ((reinterpret_cast<uintptr_t>(identity) & 63) != offset) return 2;
        for (bool wide : {false, true}) {
            auto xs = inputs(wide);
            std::vector<float> out(count);
            std::vector<uint32_t> unused;
            auto cost = [&](Function fn) { return measure(fn, false, xs, unused, out.data()); };
            cost(current);
            cost(identity);
            std::array<double, pairs> ref, control, ratio;
            for (unsigned i = 0; i < pairs; ++i) {
                if ((i + round) % 2) control[i] = cost(identity);
                ref[i] = cost(current);
                if (!((i + round) % 2)) control[i] = cost(identity);
                ratio[i] = ref[i] / control[i];
            }
            std::sort(ref.begin(), ref.end());
            std::sort(control.begin(), control.end());
            std::sort(ratio.begin(), ratio.end());
            std::printf("offset=%u dist=%s current=%.4f return=%.4f five_target=%.4f ratio=%.4f\n",
                        offset, wide ? "exponents" : "core", ref[pairs/2], control[pairs/2],
                        ref[pairs/2]/5, ratio[pairs/2]);
        }
    }
}
#endif
