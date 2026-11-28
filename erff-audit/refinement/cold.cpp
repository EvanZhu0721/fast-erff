#define main locked_verifier_main
#include "../../verify_erff.cpp"
#undef main

using namespace erff_bench;

static bool collect(Function before, Function after, std::vector<float>& nearest) {
    Function before_probe = verify::load("before-probe.dll", "fast_erff");
    Function after_probe = verify::load("after-probe.dll", "fast_erff");
    bool pass = true;
    for (unsigned mode = 0; mode < 4; ++mode) {
        verify::rounding(mode);
        unsigned old_hits = 0, new_hits = 0, set_diff = 0, value_diff = 0;
        for (uint32_t mag = 0x40000000u; mag < 0x40800000u; ++mag) {
            for (uint32_t sign : {0u, verify::sign}) {
                uint32_t input = mag | sign;
                float x = as_float(input);
                bool old_hit = bits(before_probe(x)) == input;
                bool new_hit = bits(after_probe(x)) == input;
                old_hits += old_hit;
                new_hits += new_hit;
                if (old_hit != new_hit) {
                    if (!set_diff) std::printf("first set mismatch %s x=0x%08x old=%d new=%d\n",
                                               verify::names[mode], input, old_hit, new_hit);
                    ++set_diff;
                }
                uint32_t a = bits(before(x)), b = bits(after(x));
                if (a != b) {
                    if (!value_diff) std::printf("first value mismatch %s x=0x%08x old=0x%08x new=0x%08x\n",
                                                 verify::names[mode], input, a, b);
                    ++value_diff;
                }
                if (mode == 0 && old_hit) nearest.push_back(x);
            }
        }
        std::printf("scan %-10s signed_inputs=%u old_hits=%u new_hits=%u "
                    "set_mismatches=%u release_value_mismatches=%u\n", verify::names[mode],
                    2u * (0x40800000u - 0x40000000u), old_hits, new_hits, set_diff, value_diff);
        pass &= set_diff == 0 && value_diff == 0;
    }
    return pass;
}

static void shuffle_inputs(std::vector<float>& xs) {
    uint32_t state = 0x743e2851u;
    for (unsigned n = static_cast<unsigned>(xs.size()); n > 1; --n) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        std::swap(xs[n - 1], xs[state % n]);
    }
}

static void measure_cold(Function before, Function after, const std::vector<float>& xs) {
    std::vector<uint32_t> masks(count);
    std::vector<float> out(count);
    for (unsigned i = 0; i < count; ++i)
        masks[i] = bits(before(xs[i])) ^ bits(xs[(i + 1) % count]);
    for (bool latency : {true, false}) {
        auto time = [&](Function f) { return sample(f, latency, xs, masks, out.data()); };
        time(before);
        time(after);
        std::array<double, pairs> old_ticks, new_ticks, speedups;
        for (unsigned p = 0; p < pairs; ++p) {
            if (p % 2 == 0) {
                old_ticks[p] = time(before);
                new_ticks[p] = time(after);
            } else {
                new_ticks[p] = time(after);
                old_ticks[p] = time(before);
            }
            speedups[p] = old_ticks[p] / new_ticks[p];
        }
        std::sort(old_ticks.begin(), old_ticks.end());
        std::sort(new_ticks.begin(), new_ticks.end());
        std::sort(speedups.begin(), speedups.end());
        std::printf("cold %-10s old=%.3f new=%.3f median_paired_speedup=%.4fx "
                    "p10=%.4fx p90=%.4fx\n", latency ? "latency" : "throughput",
                    old_ticks[pairs / 2], new_ticks[pairs / 2], speedups[pairs / 2],
                    speedups[(pairs - 1) / 10], speedups[(pairs - 1) * 9 / 10]);
    }
}

int main(int argc, char** argv) {
    Function before = verify::load("before.dll", "fast_erff");
    Function after = verify::load("after.dll", "fast_erff");
    Pin pin;
    if (pin.cpu < 0) {
        std::fprintf(stderr, "could not pin the timing thread\n");
        return 2;
    }
    _mm_setcsr(_mm_getcsr() & ~0x8040u);
    std::vector<float> xs;
    if (!collect(before, after, xs)) return 1;
    if (argc == 2 && std::strcmp(argv[1], "--scan-only") == 0) return 0;
    verify::rounding(0);
    const size_t unique = xs.size();
    if (unique == 0 || unique > count) {
        std::fprintf(stderr, "cannot cover %zu distinct inputs in %u slots\n", unique, count);
        return 2;
    }
    // First shuffle makes the extra copies a seeded sample of the full set.
    // Second shuffle disperses the copies. Each shuffle restarts the same seed.
    shuffle_inputs(xs);
    for (size_t i = unique; i < count; ++i) {
        float extra = xs[i % unique];
        xs.push_back(extra);
    }
    shuffle_inputs(xs);
    std::printf("cold sample: %zu distinct nearest hits (increasing magnitude, + then -), "
                "shuffle, append %zu cyclic prefix entries, reshuffle; both shuffles "
                "Fisher-Yates/xorshift32 seed=0x743e2851\n", unique, xs.size() - unique);
    std::printf("cold timing: GCC %s, TSC ticks/call, pinned logical CPU %d, nearest, "
                "FTZ/DAZ off, %u inputs x %u laps, %u alternating pairs; "
                "one warm-up per DLL per metric\n", __VERSION__, pin.cpu, count, laps, pairs);
    measure_cold(before, after, xs);
    return 0;
}
