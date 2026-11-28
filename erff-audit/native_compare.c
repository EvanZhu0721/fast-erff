// Linux C11 / OpenMP audit. Link both kernels as separate translation units.
#define _GNU_SOURCE
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <inttypes.h>
#include <omp.h>
#ifdef __linux__
#include <sched.h>
#endif
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#pragma STDC FENV_ACCESS ON

_Static_assert(sizeof(float) == 4 && FLT_RADIX == 2 && FLT_MANT_DIG == 24 &&
               FLT_MIN_EXP == -125 && FLT_MAX_EXP == 128, "requires binary32");
extern float cr_erff(float);
extern float fast_erff(float);
typedef union { uint32_t u; float f; } Bits;
typedef float (*Kernel)(float);
enum { flags = FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW | FE_INEXACT };
static const uint32_t tiny_last = 0x00716fe2u;
static const uint64_t domain = UINT64_C(1) << 32;

static void set_mode(int mode) {
    if (fesetenv(FE_DFL_ENV) || fesetround(mode) || fegetround() != mode) {
        fputs("cannot set floating-point environment\n", stderr);
        exit(2);
    }
}

// A value one quarter of a subnormal ulp below the smallest normal rounds
// outward to that normal. Read the native conversion's actual underflow flag.
static int outward_conversion_underflows(int mode) {
    if (mode != FE_UPWARD && mode != FE_DOWNWARD) return 0;
    volatile double exact = mode == FE_UPWARD ? 0x1.ffffffp-127 : -0x1.ffffffp-127;
    feclearexcept(FE_ALL_EXCEPT);
    volatile float rounded = (float)exact;
    int raised = fetestexcept(flags);
    uint32_t result = (Bits){.f = rounded}.u & 0x7fffffffu;
    if (result != 0x00800000u || (raised & ~FE_UNDERFLOW) != FE_INEXACT) {
        fprintf(stderr, "invalid outward conversion probe: result=%08" PRIx32 " flags=%x\n",
                result, raised);
        exit(2);
    }
    return !!(raised & FE_UNDERFLOW);
}

typedef struct { uint32_t bits; int raised, err; } Observation;

static inline Observation observe(Kernel fn, float x) {
    feclearexcept(flags);
    errno = EDOM;  // An unchanged nonzero sentinel distinguishes preservation from clearing.
    Bits result = {.f = fn(x)};
    int saved_errno = errno;
    return (Observation){result.u, fetestexcept(flags), saved_errno};
}

// Where erf has a simple exact rounding rule, also check return bits without
// consulting the reference. Every other return value is checked differentially.
static inline int wrong_known_bits(uint32_t u, uint32_t out, int mode, int outward) {
    uint32_t mag = u & 0x7fffffffu, sign = u ^ mag;
    if (mag == 0) return out != u;
    if (mag == tiny_last)
        return out != (sign | (mode == FE_TONEAREST || outward ? 0x00800000u : 0x007fffffu));
    if (mag > 0x7f800000u) return out != (u | 0x00400000u);
    if (mag >= 0x40800000u) {
        int unit = mag == 0x7f800000u || mode == FE_TONEAREST || outward;
        return out != (sign | (unit ? 0x3f800000u : 0x3f7fffffu));
    }
    return 0;
}

static int scan(const char *name, int mode, uint64_t index, uint64_t count) {
    uint64_t first = domain * index / count;
    uint64_t end = index + 1 == count ? domain : domain * (index + 1) / count;
    set_mode(mode);
    int native_uf = outward_conversion_underflows(mode);
    printf("mode=%s shard=%" PRIu64 "/%" PRIu64 " range=[%" PRIu64 ",%" PRIu64
           ") max_threads=%d outward_probe=%s\n", name, index, count, first, end,
           omp_get_max_threads(), mode == FE_TONEAREST || mode == FE_TOWARDZERO ? "n/a" :
           native_uf ? "underflow" : "no-underflow");
    fflush(stdout);
    uint64_t checked = 0, bits_diff = 0, flags_diff = 0, errno_diff = 0, allowed_uf = 0;
    uint64_t cand_wrong = 0, ref_wrong = 0, errors = 0;
    #pragma omp parallel reduction(+:checked,bits_diff,flags_diff,errno_diff,allowed_uf,cand_wrong,ref_wrong,errors)
    {
        set_mode(mode);
        unsigned printed = 0;
        #pragma omp for schedule(dynamic, 65536)
        for (uint64_t i = first; i < end; ++i) {
            Bits x = {.u = (uint32_t)i};
            uint32_t mag = x.u & 0x7fffffffu;
            int outward = mode == (x.u >> 31 ? FE_DOWNWARD : FE_UPWARD);
            int last_outward = mag == tiny_last && outward;
            int tiny = mag != 0 && (mag < tiny_last || (mag == tiny_last && !outward));
            int expected_flags = mag != 0 && mag < 0x7f800000u ? FE_INEXACT : 0;
            if (tiny) expected_flags |= FE_UNDERFLOW;
            if (mag > 0x7f800000u && mag < 0x7fc00000u) expected_flags |= FE_INVALID;
            int expected_errno = tiny ? ERANGE : EDOM;
            Observation c = observe(fast_erff, x.f);
            Observation r = observe(cr_erff, x.f);
            int allowed = native_uf && last_outward && c.raised == expected_flags &&
                          r.raised == (expected_flags | FE_UNDERFLOW);
            int c_bad = c.raised != expected_flags || c.err != expected_errno ||
                        wrong_known_bits(x.u, c.bits, mode, outward);
            int r_bad = (!allowed && r.raised != expected_flags) || r.err != expected_errno ||
                        wrong_known_bits(x.u, r.bits, mode, outward);
            int bad = c.bits != r.bits || c_bad || r_bad;
            ++checked;
            bits_diff += c.bits != r.bits;
            flags_diff += c.raised != r.raised;
            errno_diff += c.err != r.err;
            allowed_uf += allowed;
            cand_wrong += c_bad;
            ref_wrong += r_bad;
            errors += bad;
            if (mag == tiny_last || (bad && printed < 2)) {
                if (bad) ++printed;
                #pragma omp critical
                printf("%s mode=%s x=%08" PRIx32 " fast=%08" PRIx32 "/%x/%d"
                       " core=%08" PRIx32 "/%x/%d expected_flags=%x expected_errno=%d"
                       " allowed_core_uf=%d\n", bad ? "error" : "boundary", name, x.u,
                       c.bits, c.raised, c.err, r.bits, r.raised, r.err, expected_flags,
                       expected_errno, allowed);
            }
        }
    }
    printf("result mode=%s shard=%" PRIu64 "/%" PRIu64 " checked=%" PRIu64
           " bits_diff=%" PRIu64 " flags_diff=%" PRIu64 " errno_diff=%" PRIu64
           " allowed_core_uf=%" PRIu64 " candidate_wrong=%" PRIu64
           " baseline_unexpected=%" PRIu64 " errors=%" PRIu64 "\n", name, index, count,
           checked, bits_diff, flags_diff, errno_diff, allowed_uf, cand_wrong, ref_wrong, errors);
    return errors != 0 || checked != end - first;
}

// Reproduce the two distributions and XOR dependency chain in verify_erff.cpp.
enum { samples = 4080, laps = 32, pairs = 21 };
static float inputs[samples];
static uint32_t masks[samples];
static volatile float outputs[samples];
static volatile uint32_t sink;

static uint32_t random_word(uint32_t *state) {
    uint32_t r = *state;
    r ^= r << 13;
    r ^= r >> 17;
    r ^= r << 5;
    return *state = r;
}

static uint64_t now_ns(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts)) { perror("clock_gettime"); exit(2); }
    return (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec;
}

static double time_kernel(Kernel target, int latency) {
    Kernel volatile dispatch = target;
    Kernel fn = dispatch;
    uint32_t x = (Bits){.f = inputs[0]}.u;
    uint64_t start = now_ns();
    if (latency) {
        for (int lap = 0; lap < laps; ++lap)
            for (int i = 0; i < samples; ++i)
                x = (Bits){.f = fn((Bits){.u = x}.f)}.u ^ masks[i];
        sink = x;
    } else {
        for (int lap = 0; lap < laps; ++lap)
            for (int i = 0; i < samples; ++i)
                outputs[i] = fn(inputs[i]);
    }
    return (double)(now_ns() - start) / (samples * laps);
}

static int order_double(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

static int bench(void) {
    set_mode(FE_TONEAREST);
    int pinned_cpu = -1;
#ifdef __linux__
    cpu_set_t mask;
    if (sched_getaffinity(0, sizeof mask, &mask) == 0) {
        for (int i = 0; i < CPU_SETSIZE; ++i) {
            if (!CPU_ISSET(i, &mask)) continue;
            CPU_ZERO(&mask);
            CPU_SET(i, &mask);
            if (sched_setaffinity(0, sizeof mask, &mask) == 0) pinned_cpu = i;
            break;
        }
    }
#endif
    printf("bench clock=CLOCK_MONOTONIC unit=ns/call mode=RN pinned_cpu=%d"
           " inputs=%d laps=%d alternating_pairs=%d\n", pinned_cpu, samples, laps, pairs);
    for (int exp = 0; exp <= 1; ++exp) {
        uint32_t state = 0x743e2851u;
        for (unsigned i = 0; i < samples; ++i) {
            uint32_t r = random_word(&state);
            uint32_t sign = (i / 255u % 2u) << 31;
            inputs[i] = exp ? (Bits){.u = sign | ((i % 255u) << 23) | (r & 0x7fffffu)}.f
                            : (float)(r >> 8) * 0x1p-21f - 4.0f;
        }
        for (unsigned i = samples; i > 1; --i) {
            unsigned j = random_word(&state) % i;
            float swap = inputs[i - 1];
            inputs[i - 1] = inputs[j];
            inputs[j] = swap;
        }
        for (int i = 0; i < samples; ++i) {
            uint32_t expected = (Bits){.f = cr_erff(inputs[i])}.u;
            if ((Bits){.f = fast_erff(inputs[i])}.u != expected) {
                fprintf(stderr, "benchmark seed disagreement at input=%08" PRIx32 "\n",
                        (Bits){.f = inputs[i]}.u);
                return 1;
            }
            masks[i] = expected ^ (Bits){.f = inputs[(i + 1) % samples]}.u;
        }
        for (int latency = 1; latency >= 0; --latency) {
            double base[pairs], cand[pairs], ratio[pairs];
            time_kernel(cr_erff, latency);
            time_kernel(fast_erff, latency);
            for (int i = 0; i < pairs; ++i) {
                if (i & 1) cand[i] = time_kernel(fast_erff, latency);
                base[i] = time_kernel(cr_erff, latency);
                if (!(i & 1)) cand[i] = time_kernel(fast_erff, latency);
                ratio[i] = base[i] / cand[i];
            }
            qsort(base, pairs, sizeof *base, order_double);
            qsort(cand, pairs, sizeof *cand, order_double);
            qsort(ratio, pairs, sizeof *ratio, order_double);
            printf("bench distribution=%s metric=%s baseline_ns=%.4f candidate_ns=%.4f"
                   " speedup=%.4f p10=%.4f p90=%.4f\n",
                   exp ? "all-finite-exp" : "uniform[-4,4)", latency ? "latency" : "throughput",
                   base[pairs / 2], cand[pairs / 2], ratio[pairs / 2], ratio[2], ratio[18]);
        }
    }
    return 0;
}

static uint64_t shard_number(const char *arg) {
    char *end;
    unsigned long long n = strtoull(arg, &end, 10);
    if (*arg < '0' || *arg > '9' || *end || n > domain) {
        fprintf(stderr, "invalid shard number: %s\n", arg);
        exit(2);
    }
    return (uint64_t)n;
}

int main(int argc, char **argv) {
    const char *names[] = {"RN", "RD", "RU", "RZ"};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    if (argc == 2 && strcmp(argv[1], "--bench") == 0) return bench();
    if (argc == 2 || argc == 4) {
        uint64_t index = argc == 4 ? shard_number(argv[2]) : 0;
        uint64_t count = argc == 4 ? shard_number(argv[3]) : 1;
        for (int i = 0; i < 4; ++i)
            if (strcmp(argv[1], names[i]) == 0 && index < count)
                return scan(names[i], modes[i], index, count);
    }
    fprintf(stderr, "usage: %s {RN|RD|RU|RZ} [SHARD_INDEX SHARD_COUNT] | --bench\n", argv[0]);
    return 2;
}
