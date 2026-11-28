// Independent scalar binary32 verifier. Compile once and load each implementation
// as a separate library so the oracle and caller cannot be inlined into a kernel.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cfenv>
#include <chrono>
#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <mutex>
#include <thread>
#include <vector>
#include <immintrin.h>
#include <windows.h>
#include <mpfr.h>

#if defined(__FAST_MATH__) || !defined(__FMA__)
#error Build with -O3 -fno-fast-math -mfma.
#endif
static_assert(std::numeric_limits<float>::is_iec559 && sizeof(float) == 4);
static_assert(std::numeric_limits<double>::is_iec559 && sizeof(double) == 8);

// Independent positive-magnitude reference. Run init_oracle() once before workers.
// The binary64 screen requires round-to-nearest and IEEE gradual underflow.
#include <mpfr.h>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>

struct Truth { uint32_t nearest, down, up; };
static thread_local uint64_t oracle_fallbacks = 0;

namespace erf_reference {
static double table[1024][8];

static inline uint32_t bits(float f) {
    uint32_t u;
    std::memcpy(&u, &f, sizeof(u));
    return u;
}

static inline float value(uint32_t u) {
    float f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
}

static double certified_coefficient(mpfr_srcptr lo, mpfr_srcptr hi) {
    const double a = mpfr_get_d(lo, MPFR_RNDN);
    const double b = mpfr_get_d(hi, MPFR_RNDN);
    if (a != b) std::abort();
    return a;
}

static Truth slow(uint32_t magnitude) {
    ++oracle_fallbacks;
    mpfr_t x, lo, hi;
    mpfr_init2(x, 24);
    mpfr_inits2(200, lo, hi, (mpfr_ptr)0);
    mpfr_set_flt(x, value(magnitude), MPFR_RNDN);
    Truth result;
    for (;;) {
        mpfr_erf(lo, x, MPFR_RNDD);
        mpfr_erf(hi, x, MPFR_RNDU);
        result = {bits(mpfr_get_flt(lo, MPFR_RNDN)), bits(mpfr_get_flt(lo, MPFR_RNDD)),
                  bits(mpfr_get_flt(lo, MPFR_RNDU))};
        if (result.nearest == bits(mpfr_get_flt(hi, MPFR_RNDN)) &&
            result.down == bits(mpfr_get_flt(hi, MPFR_RNDD)) &&
            result.up == bits(mpfr_get_flt(hi, MPFR_RNDU))) break;
        const mpfr_prec_t next = 2 * mpfr_get_prec(lo);
        mpfr_set_prec(lo, next);
        mpfr_set_prec(hi, next);
    }
    mpfr_clears(x, lo, hi, (mpfr_ptr)0);
    return result;
}
} // namespace erf_reference

static void init_oracle() {
    using namespace erf_reference;
    mpfr_t c, neg2c, z, factor_lo, factor_hi, d_lo, d_hi, lo, hi;
    mpfr_t h_prev, h, h_next, term;
    mpfr_inits2(200, c, neg2c, z, factor_lo, factor_hi, d_lo, d_hi, lo, hi,
                h_prev, h, h_next, term, (mpfr_ptr)0);
    mpfr_const_pi(lo, MPFR_RNDD);
    mpfr_const_pi(hi, MPFR_RNDU);
    mpfr_sqrt(lo, lo, MPFR_RNDD);
    mpfr_sqrt(hi, hi, MPFR_RNDU);
    mpfr_ui_div(factor_lo, 2, hi, MPFR_RNDD);
    mpfr_ui_div(factor_hi, 2, lo, MPFR_RNDU);
    for (int i = 0; i < 1024; ++i) {
        mpfr_set_ui_2exp(c, i, -8, MPFR_RNDN);
        mpfr_erf(lo, c, MPFR_RNDD);
        mpfr_erf(hi, c, MPFR_RNDU);
        table[i][0] = certified_coefficient(lo, hi);
        mpfr_mul_si(neg2c, c, -2, MPFR_RNDN);
        mpfr_sqr(z, c, MPFR_RNDN);
        mpfr_neg(z, z, MPFR_RNDN);
        mpfr_exp(d_lo, z, MPFR_RNDD);
        mpfr_exp(d_hi, z, MPFR_RNDU);
        mpfr_mul(d_lo, d_lo, factor_lo, MPFR_RNDD);
        mpfr_mul(d_hi, d_hi, factor_hi, MPFR_RNDU);
        mpfr_set_zero(h_prev, 1);
        mpfr_set_ui(h, 1, MPFR_RNDN);
        unsigned factorial = 1;
        for (int k = 1; k <= 7; ++k) {
            factorial *= k;
            // h is the (k-1)-th derivative of exp(-c^2) divided by exp(-c^2).
            // The recurrence is exact: dyadic denominator <= 256^7 and
            // |h_n| <= 16^n for n <= 7, including intermediate products.
            const bool negative = mpfr_sgn(h) < 0;
            mpfr_mul(lo, negative ? d_hi : d_lo, h, MPFR_RNDD);
            mpfr_mul(hi, negative ? d_lo : d_hi, h, MPFR_RNDU);
            mpfr_div_ui(lo, lo, factorial, MPFR_RNDD);
            mpfr_div_ui(hi, hi, factorial, MPFR_RNDU);
            table[i][k] = certified_coefficient(lo, hi);
            mpfr_mul(h_next, neg2c, h, MPFR_RNDN);
            mpfr_mul_ui(term, h_prev, 2 * (k - 1), MPFR_RNDN);
            mpfr_sub(h_next, h_next, term, MPFR_RNDN);
            mpfr_swap(h_prev, h);
            mpfr_swap(h, h_next);
        }
    }
    // Strict monotonicity and erf(finite x) < 1 settle the entire finite tail.
    mpfr_set_ui(c, 4, MPFR_RNDN);
    mpfr_erf(lo, c, MPFR_RNDD);
    if (mpfr_cmp_d(lo, 1.0 - 0x1p-25) <= 0) std::abort();
    mpfr_clears(c, neg2c, z, factor_lo, factor_hi, d_lo, d_hi, lo, hi,
                h_prev, h, h_next, term, (mpfr_ptr)0);
}

static inline Truth oracle(uint32_t magnitude) {
    using namespace erf_reference;
    constexpr uint32_t one = 0x3f800000u;
    if (!magnitude) return {0, 0, 0};
    if (magnitude >= 0x40800000u) {
        return {one, magnitude == 0x7f800000u ? one : one - 1, one};
    }
    const double x = value(magnitude);
    double y, radius;
    if (magnitude < 0x32800000u) { // x < 2^-26
        // |erf(x) - 2x/sqrt(pi)| <= 2x^3/(3sqrt(pi)). The constant and
        // product each incur at most one binary64 unit roundoff (2^-53).
        y = table[0][1] * x;
        radius = 0x1p-50 * x;
    } else {
        const int i = static_cast<int>(x * 256.0);
        const double t = x - i * 0x1p-8; // Exact dyadic subtraction.
        const double *a = table[i];
        y = a[7];
        for (int k = 6; k >= 0; --k) y = y * t + a[k];
        // On |z-c|=1, |erf'(z)| <= (2/sqrt(pi))*e < 4. Cauchy's
        // estimate gives |a_k| <= 4/k for k>=1. Thus the remainder is
        // <= 4t^8/(1-t) and the absolute polynomial sum <= 2c+4t/(1-t)
        // <= 5x. Coefficient rounding and <=14 Horner operations give
        // relative factor gamma_15 = 15u/(1-15u), u=2^-53, on this sum.
        // Their combined error plus the remainder is < 2^-46*x.
        radius = 0x1p-46 * x;
    }
    const float nearest = static_cast<float>(y);
    const uint32_t n = bits(nearest);
    const double delta = y - static_cast<double>(nearest);
    if (std::fabs(delta) > radius) {
        const uint32_t down = delta > 0.0 ? n : n - 1;
        const uint32_t up = down + 1;
        const double midpoint = (static_cast<double>(value(down)) + value(up)) * 0.5;
        // These differences and the midpoint are exact in binary64. Of the
        // two endpoints, 'nearest' is closest to y. Clearing it and the
        // midpoint certifies all three positive-magnitude rounding results.
        if (std::fabs(y - midpoint) > radius) return {n, down, up};
    }
    return slow(magnitude);
}

#include <algorithm>
#include <array>
#include <atomic>
#include <cfenv>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__) || defined(_M_IX86)
#include <immintrin.h>
#ifdef _MSC_VER
#include <intrin.h>
#endif
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__linux__)
#include <sched.h>
#endif

namespace erff_bench {
using Function = float (*)(float);
constexpr unsigned count = 255 * 16, laps = 32, pairs = 21;
volatile uint32_t sink;

uint32_t bits(float x) {
    uint32_t u;
    std::memcpy(&u, &x, sizeof u);
    return u;
}

float as_float(uint32_t u) {
    float x;
    std::memcpy(&x, &u, sizeof x);
    return x;
}

struct Pin {
    int cpu = -1;
#ifdef _WIN32
    DWORD_PTR previous = 0;
    Pin() {
        DWORD_PTR allowed, system;
        if (!GetProcessAffinityMask(GetCurrentProcess(), &allowed, &system) || !allowed) return;
        DWORD_PTR bit = allowed & (DWORD_PTR{1} << 4);
        if (!bit) bit = allowed & (0 - allowed);
        previous = SetThreadAffinityMask(GetCurrentThread(), bit);
        if (previous) {
            cpu = 0;
            while ((bit >>= 1) != 0) ++cpu;
        }
    }
    ~Pin() { if (previous) SetThreadAffinityMask(GetCurrentThread(), previous); }
#elif defined(__linux__)
    cpu_set_t previous;
    Pin() {
        if (sched_getaffinity(0, sizeof previous, &previous)) return;
        int i = 4;
        if (!CPU_ISSET(i, &previous)) {
            for (i = 0; i < CPU_SETSIZE && !CPU_ISSET(i, &previous); ++i) {}
            if (i == CPU_SETSIZE) return;
        }
        cpu_set_t selected;
        CPU_ZERO(&selected);
        CPU_SET(i, &selected);
        if (!sched_setaffinity(0, sizeof selected, &selected)) cpu = i;
    }
    ~Pin() { if (cpu >= 0) sched_setaffinity(0, sizeof previous, &previous); }
#endif
};

std::vector<float> inputs(bool all_exponents) {
    uint32_t state = 0x743e2851u;
    auto random = [&]() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    };
    std::vector<float> xs(count);
    for (unsigned i = 0; i < count; ++i) {
        uint32_t r = random();
        if (all_exponents) {
            uint32_t sign = (i / 255u % 2u) << 31;
            xs[i] = as_float(sign | ((i % 255u) << 23) | (r & 0x7fffffu));
        } else {
            xs[i] = static_cast<float>(r >> 8) * 0x1p-21f - 4.0f;
        }
    }
    for (unsigned i = count; i > 1; --i) std::swap(xs[i - 1], xs[random() % i]);
    return xs;
}

uint64_t timestamp() {
    std::atomic_signal_fence(std::memory_order_seq_cst);
    _mm_lfence();
    uint64_t stamp = __rdtsc();
    _mm_lfence();
    std::atomic_signal_fence(std::memory_order_seq_cst);
    return stamp;
}

// The returned bits select the next exact input, including across lap boundaries.
// A volatile pointer load once per block keeps both implementations out of line.
double sample(Function target, bool latency, const std::vector<float>& xs,
              const std::vector<uint32_t>& masks, volatile float* out) {
    Function volatile dispatch = target;
    Function fn = dispatch;
    uint64_t begin, end;
    if (latency) {
        uint32_t x = bits(xs.front());
        begin = timestamp();
        for (unsigned lap = 0; lap < laps; ++lap)
            for (uint32_t mask : masks) x = bits(fn(as_float(x))) ^ mask;
        sink = x;
        end = timestamp();
    } else {
        begin = timestamp();
        for (unsigned lap = 0; lap < laps; ++lap)
            for (unsigned i = 0; i < count; ++i) out[i] = fn(xs[i]);
        end = timestamp();
    }
    return static_cast<double>(end - begin) / (count * laps);
}

bool measure(Function baseline, Function candidate, bool all_exponents) {
    const std::vector<float> xs = inputs(all_exponents);
    std::vector<uint32_t> masks(count);
    std::vector<float> out(count);
    for (unsigned i = 0; i < count; ++i) {
        uint32_t expected = bits(baseline(xs[i]));
        if (bits(candidate(xs[i])) != expected) {
            std::printf("bench: output mismatch in nearest mode at x=0x%08x\n", bits(xs[i]));
            return false;
        }
        masks[i] = expected ^ bits(xs[(i + 1) % count]);
    }
    bool pass = true;
    for (bool latency : {true, false}) {
        auto time = [&](Function f) { return sample(f, latency, xs, masks, out.data()); };
        time(baseline);
        time(candidate);
        std::array<double, pairs> base, cand, ratio;
        for (unsigned p = 0; p < pairs; ++p) {
            if (p % 2 == 0) { base[p] = time(baseline); cand[p] = time(candidate); }
            else            { cand[p] = time(candidate); base[p] = time(baseline); }
            ratio[p] = base[p] / cand[p];
        }
        std::sort(base.begin(), base.end());
        std::sort(cand.begin(), cand.end());
        std::sort(ratio.begin(), ratio.end());
        double median = ratio[pairs / 2], p10 = ratio[(pairs - 1) / 10];
        bool row_ok = median >= 1.05 && p10 > 1.0;
        std::printf("bench %-14s %-10s base %8.3f cand %8.3f paired speedup %.4fx "
                    "[p10 %.4fx, p90 %.4fx] %s\n", all_exponents ? "all-finite-exp" : "uniform[-4,4)",
                    latency ? "latency" : "throughput", base[pairs / 2], cand[pairs / 2],
                    median, p10, ratio[(pairs - 1) * 9 / 10], row_ok ? "PASS" : "MISS");
        pass &= row_ok;
    }
    return pass;
}
} // namespace erff_bench

int run_benchmark(float (*baseline)(float), float (*candidate)(float)) {
    using namespace erff_bench;
    Pin pin;
    if (pin.cpu < 0) {
        std::fprintf(stderr, "bench: could not pin the timing thread to one logical CPU\n");
        return 2;
    }
    std::fenv_t saved;
    unsigned mxcsr = _mm_getcsr();
    if (std::fegetenv(&saved) || std::fesetround(FE_TONEAREST)) {
        std::fprintf(stderr, "bench: could not set round-to-nearest\n");
        return 2;
    }
    _mm_setcsr(_mm_getcsr() & ~((1u << 15) | (1u << 6)));
    std::printf("bench: TSC ticks/call (reference cycles), pinned logical CPU %d, nearest, "
                "FTZ/DAZ off, %u inputs x %u laps, %u alternating pairs; "
                "per-row pass: paired median >= 1.05x and p10 > 1.00x\n", pin.cpu, count, laps, pairs);
    bool core = measure(baseline, candidate, false);
    bool exponents = measure(baseline, candidate, true);
    std::fesetenv(&saved);
    _mm_setcsr(mxcsr);
    return core && exponents ? 0 : 1;
}
#else
int run_benchmark(float (*)(float), float (*)(float)) {
    std::fprintf(stderr, "bench: x86 TSC required\n");
    return 2;
}
#endif

namespace verify {
using Kernel = float (*)(float);
constexpr int modes[] = {FE_TONEAREST, FE_TOWARDZERO, FE_UPWARD, FE_DOWNWARD};
constexpr const char *names[] = {"nearest", "towardzero", "upward", "downward"};
constexpr uint64_t magnitude_count = UINT64_C(1) << 31;
constexpr uint32_t sign = 0x80000000u;
constexpr uint32_t infinity = 0x7f800000u;

Kernel load(const char *path, const char *symbol) {
    HMODULE library = LoadLibraryA(path);
    FARPROC f = library ? GetProcAddress(library, symbol) : nullptr;
    if (!f) {
        std::fprintf(stderr, "Cannot load %s from %s (Windows error %lu)\n", symbol, path, GetLastError());
        std::exit(2);
    }
    return reinterpret_cast<Kernel>(f);
}

void rounding(unsigned mode) {
    constexpr unsigned csr_modes[] = {_MM_ROUND_NEAREST, _MM_ROUND_TOWARD_ZERO, _MM_ROUND_UP, _MM_ROUND_DOWN};
    if (std::fesetround(modes[mode]) || (_mm_getcsr() & (0x8040u | _MM_ROUND_MASK)) != csr_modes[mode]) {
        std::fprintf(stderr, "Rounding mode, FTZ or DAZ setup failed\n");
        std::abort();
    }
}

struct Difference { uint32_t input, got, expected; unsigned mode; };
struct Counts {
    uint64_t tests[4]{}, errors[4]{}, fallbacks{};
    std::vector<Difference> examples;
};

void compare(Kernel f, uint32_t input, uint32_t expected, unsigned mode, Counts &counts) {
    uint32_t got = std::bit_cast<uint32_t>(f(std::bit_cast<float>(input)));
    if (got != expected) {
        ++counts.errors[mode];
        if (counts.examples.size() < 4096) counts.examples.push_back({input, got, expected, mode});
    }
}

int exhaust(Kernel f, uint64_t begin, uint64_t end, unsigned workers) {
    rounding(0);
    init_oracle();
    const auto start = std::chrono::steady_clock::now();
    constexpr uint32_t block = 4096;
    std::atomic<uint64_t> next{begin}, finished{0};
    std::vector<Counts> totals(workers);
    std::vector<std::thread> threads;
    for (unsigned worker = 0; worker < workers; ++worker) {
        threads.emplace_back([&, worker] {
            auto &counts = totals[worker];
            std::array<Truth, block> truths;
            for (;;) {
                uint64_t base = next.fetch_add(block, std::memory_order_relaxed);
                if (base >= end) break;
                uint32_t size = static_cast<uint32_t>(std::min<uint64_t>(block, end - base));
                rounding(0);
                for (uint32_t j = 0; j < size; ++j) {
                    uint32_t m = static_cast<uint32_t>(base + j);
                    // Preserve NaN sign/payload, set the quiet bit for sNaNs.
                    uint32_t q = m | 0x00400000u;
                    truths[j] = m <= infinity ? oracle(m) : Truth{q,q,q};
                }
                for (unsigned k = 0; k < 4; ++k) {
                    rounding(k);
                    for (uint32_t j = 0; j < size; ++j) {
                        const Truth t = truths[j];
                        uint32_t m = static_cast<uint32_t>(base + j);
                        uint32_t pos = k == 0 ? t.nearest : k == 2 ? t.up : t.down;
                        uint32_t neg = k == 0 ? t.nearest : k == 3 ? t.up : t.down;
                        compare(f, m, pos, k, counts);
                        compare(f, sign | m, sign | neg, k, counts);
                    }
                    counts.tests[k] += 2u * size;
                }
                auto done = finished.fetch_add(size, std::memory_order_relaxed) + size;
                if (done / (1u << 27) != (done - size) / (1u << 27)) {
                    std::printf("magnitudes completed %" PRIu64 "/%" PRIu64 "\n", done, end - begin);
                    std::fflush(stdout);
                }
            }
            counts.fallbacks = oracle_fallbacks;
            mpfr_free_cache2(MPFR_FREE_LOCAL_CACHE);
        });
    }
    for (auto &t : threads) t.join();
    Counts all;
    for (const auto &c : totals) {
        all.fallbacks += c.fallbacks;
        for (unsigned k = 0; k < 4; ++k) {
            all.tests[k] += c.tests[k];
            all.errors[k] += c.errors[k];
        }
        all.examples.insert(all.examples.end(), c.examples.begin(), c.examples.end());
    }
    std::sort(all.examples.begin(), all.examples.end(), [](auto a, auto b) {
        return a.input < b.input || (a.input == b.input && a.mode < b.mode);
    });
    for (size_t i = 0; i < std::min<size_t>(4096, all.examples.size()); ++i) {
        auto d = all.examples[i];
        std::printf("mismatch %08" PRIx32 " %-10s got=%08" PRIx32 " expected=%08" PRIx32 "\n",
                    d.input, names[d.mode], d.got, d.expected);
    }
    bool ok = true;
    for (unsigned k = 0; k < 4; ++k) {
        std::printf("%-10s tested=%" PRIu64 " errors=%" PRIu64 "\n", names[k], all.tests[k], all.errors[k]);
        ok &= all.tests[k] == 2 * (end-begin) && all.errors[k] == 0;
    }
    std::printf("%s magnitudes=[0x%08" PRIx64 ",0x%08" PRIx64 ") workers=%u mpfr_fallbacks=%" PRIu64 " elapsed_s=%.3f\n",
                begin == 0 && end == magnitude_count ? "FULL" : "PARTIAL", begin, end, workers, all.fallbacks,
                std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
    return ok ? 0 : 1;
}
}

int main(int argc, char **argv) {
    using namespace verify;
    if (argc < 2 || (!std::strcmp(argv[1],"bench") ? argc != 2 : (argc != 2 && argc != 5))) {
        std::fprintf(stderr,"verify_erff baseline|candidate [begin_mag end_mag workers] | bench\n");
        return 2;
    }
    auto baseline = load("build/coremath.dll", "cr_erff");
    if (!std::strcmp(argv[1],"bench"))
        return run_benchmark(baseline, load("build/candidate.dll", "fast_erff"));
    bool official = !std::strcmp(argv[1],"baseline");
    if (!official && std::strcmp(argv[1],"candidate")) return 2;
    uint64_t begin = 0, end = magnitude_count;
    unsigned n = std::max(1u,std::thread::hardware_concurrency());
    if (argc == 5) {
        begin = std::stoull(argv[2], nullptr, 0);
        end = std::stoull(argv[3], nullptr, 0);
        n = std::stoul(argv[4]);
        if (begin >= end || end > magnitude_count || !n || n > 256) return 2;
    }
    std::printf("kernel=%s compiler=%s MPFR=%s\n",argv[1],__VERSION__,mpfr_get_version());
    return exhaust(official ? baseline : load("build/candidate.dll","fast_erff"), begin, end, n);
}
