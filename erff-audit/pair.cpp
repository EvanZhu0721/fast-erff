#define NOMINMAX
#include <windows.h>
#include <immintrin.h>
#include <algorithm>
#include <bit>
#include <cfenv>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <thread>
#include <vector>

static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559);
using Kernel = float (*)(float);
constexpr uint64_t domain = UINT64_C(1) << 32;
constexpr unsigned flush_modes = (1u << 15) | (1u << 6);

Kernel load(const char* path, const char* symbol) {
    HMODULE dll = LoadLibraryA(path);
    FARPROC address = dll ? GetProcAddress(dll, symbol) : nullptr;
    if (!address) {
        std::fprintf(stderr, "%s!%s load failed, Windows error %lu\n", path, symbol, GetLastError());
        std::exit(2);
    }
    return reinterpret_cast<Kernel>(address);
}

struct Mode {
    const char* name;
    int fe;
    unsigned csr;
};

void check_mode(const Mode& mode) {
    unsigned csr = _mm_getcsr();
    if (std::fegetround() != mode.fe || (csr & (flush_modes | _MM_ROUND_MASK)) != mode.csr) {
        std::fprintf(stderr, "invalid floating-point environment for %s, MXCSR=0x%08x\n", mode.name, csr);
        std::exit(2);
    }
}

struct WorkerResult {
    uint64_t tested{}, errors{};
    uint32_t first{}, baseline{}, candidate{};
};

int main() {
    auto baseline = load("build/coremath.dll", "cr_erff");
    auto candidate = load("build/candidate.dll", "fast_erff");
    const Mode modes[] = {
        {"nearest", FE_TONEAREST, _MM_ROUND_NEAREST},
        {"towardzero", FE_TOWARDZERO, _MM_ROUND_TOWARD_ZERO},
        {"upward", FE_UPWARD, _MM_ROUND_UP},
        {"downward", FE_DOWNWARD, _MM_ROUND_DOWN}
    };
    const unsigned workers = std::max(1u, std::thread::hardware_concurrency());
    std::printf("baseline=build/coremath.dll!cr_erff candidate=build/candidate.dll!fast_erff "
                "workers=%u compiler=%s\n", workers, __VERSION__);
    bool passed = true;
    for (const Mode& mode : modes) {
        std::vector<WorkerResult> results(workers);
        std::vector<std::thread> threads;
        for (unsigned worker = 0; worker < workers; ++worker) {
            threads.emplace_back([&, worker] {
                if (std::fesetround(mode.fe)) std::exit(2);
                _mm_setcsr(_mm_getcsr() & ~flush_modes);
                check_mode(mode);
                WorkerResult local;
                // Disjoint integer intervals include both signs and all NaN payloads.
                const uint64_t end = domain * (worker + 1) / workers;
                for (uint64_t i = domain * worker / workers; i < end; ++i) {
                    const auto bits = static_cast<uint32_t>(i);
                    const float x = std::bit_cast<float>(bits);
                    const auto a = std::bit_cast<uint32_t>(baseline(x));
                    const auto b = std::bit_cast<uint32_t>(candidate(x));
                    if (a != b) {
                        if (!local.errors) {
                            local.first = bits;
                            local.baseline = a;
                            local.candidate = b;
                        }
                        ++local.errors;
                    }
                    ++local.tested;
                }
                check_mode(mode);
                results[worker] = local;
            });
        }
        for (auto& thread : threads) thread.join();
        uint64_t tested = 0, errors = 0;
        for (const auto& r : results) {
            if (!errors && r.errors)
                std::printf("first %s input=%08" PRIx32 " baseline=%08" PRIx32
                            " candidate=%08" PRIx32 "\n", mode.name, r.first, r.baseline, r.candidate);
            tested += r.tested;
            errors += r.errors;
        }
        std::printf("%-10s tested=%" PRIu64 " mismatches=%" PRIu64
                    " ftz=0 daz=0 mxcsr_round=0x%04x\n", mode.name, tested, errors, mode.csr);
        std::fflush(stdout);
        passed &= tested == domain && errors == 0;
    }
    return passed ? 0 : 1;
}
