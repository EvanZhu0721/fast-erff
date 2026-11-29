// Measure the same set of all-exponent inputs at longer permutation periods.
// Run with the previous and patched DLLs in build/ under the working directory.
#define main locked_main
#include "../verify_erff.cpp"
#undef main
#include <random>

int main() {
    using namespace erff_bench;
    Pin pin;
    if (pin.cpu < 0 || std::fesetround(FE_TONEAREST)) return 2;
    _mm_setcsr(_mm_getcsr() & ~((1u << 15) | (1u << 6)));
    auto reference = verify::load("build/previous.dll", "fast_erff");
    auto candidate = verify::load("build/candidate.dll", "fast_erff");
    auto block = inputs(true);
    std::printf("diagnostic all-exponent latency, cpu=%d, %u laps, %u alternating pairs\n",
                pin.cpu, laps, pairs);

    for (unsigned blocks : {1u, 4u, 16u, 32u}) {
        std::vector<float> xs;
        for (unsigned j = 0; j < blocks; ++j) xs.insert(xs.end(), block.begin(), block.end());
        if (blocks != 1) {
            std::mt19937 generator(20261129);
            std::shuffle(xs.begin(), xs.end(), generator);
        }

        std::vector<uint32_t> masks(xs.size());
        for (size_t i = 0; i < xs.size(); ++i) {
            uint32_t expected = bits(reference(xs[i]));
            if (bits(candidate(xs[i])) != expected) return 1;
            masks[i] = expected ^ bits(xs[(i + 1) % xs.size()]);
        }

        // sample traverses every mask in the latency loop and divides by count*laps.
        // The longer lists contain exactly blocks*count masks.
        auto time = [&](Function fn) { return sample(fn, true, xs, masks, nullptr) / blocks; };
        time(reference);
        time(candidate);
        std::array<double, pairs> before, after, ratios;
        for (unsigned pair = 0; pair < pairs; ++pair) {
            if (pair % 2) after[pair] = time(candidate);
            before[pair] = time(reference);
            if (!(pair % 2)) after[pair] = time(candidate);
            ratios[pair] = before[pair] / after[pair];
        }
        std::sort(before.begin(), before.end());
        std::sort(after.begin(), after.end());
        std::sort(ratios.begin(), ratios.end());
        std::printf("chain_period=%zu previous_tsc=%.4f candidate_tsc=%.4f ratio=%.4f p10=%.4f p90=%.4f\n",
                    xs.size(), before[pairs/2], after[pairs/2], ratios[pairs/2],
                    ratios[(pairs-1)/10], ratios[(pairs-1)*9/10]);
    }
}
