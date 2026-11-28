#include <fenv.h>
#include <inttypes.h>
#include <omp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xmmintrin.h>

#pragma STDC FENV_ACCESS ON

extern float cr_erff(float);
extern float fast_erff(float);
typedef union { uint32_t u; float f; } Bits;
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
static const char *names[] = {"RN", "RD", "RU", "RZ"};
enum { HW_INVALID = 1, HW_DIVZERO = 4, HW_OVERFLOW = 8, HW_UNDERFLOW = 16,
       HW_INEXACT = 32, STANDARD_MASK = 61 };
typedef struct {
    uint64_t flags_diff, values_diff, invalid_diff, underflow_diff, inexact_diff;
    uint64_t candidate_invalid_or_inexact_wrong, baseline_invalid_or_inexact_wrong;
    uint64_t candidate_flags[64], baseline_flags[64];
} Counts;

static unsigned mode_start(int mode) {
    if (fesetround(modes[mode]) != 0 || fegetround() != modes[mode]) abort();
    unsigned control = _mm_getcsr() & ~(0x8040u | 0x3fu);
    if (control != (0x1f80u | ((unsigned)mode << 13))) abort();
    _mm_setcsr(control);
    return control;
}

static void check_mapping(void) {
    unsigned base = mode_start(0);
    const int crt[] = {FE_INVALID, FE_DIVBYZERO, FE_OVERFLOW, FE_UNDERFLOW, FE_INEXACT};
    const int hw[] = {HW_INVALID, HW_DIVZERO, HW_OVERFLOW, HW_UNDERFLOW, HW_INEXACT};
    for (int i = 0; i < 5; i++) {
        if (feclearexcept(FE_ALL_EXCEPT) != 0) abort();
        _mm_setcsr(base | hw[i]);
        int actual = fetestexcept(FE_ALL_EXCEPT);
        printf("mapping mxcsr=0x%02x crt=0x%02x expected_crt=0x%02x\n", hw[i], actual, crt[i]);
        if (actual != crt[i]) abort();
    }
    _mm_setcsr(base);
}

static void probe(void) {
    const uint32_t inputs[] = {0, 1, 0x00716fe0, 0x00716fe1, 0x00716fe2, 0x00716fe3,
        0x007fffff, 0x00800000, 0x327fffff, 0x32800000, 0x3f800000, 0x40800000,
        0x7f7fffff, 0x7f800000, 0x7f800001, 0x7fbfffff, 0x7fc00001, 0x7fffffff};
    for (int mode = 0; mode < 4; mode++) {
        unsigned control = mode_start(mode);
        for (unsigned i = 0; i < sizeof(inputs)/sizeof(*inputs); i++) {
            for (unsigned sign = 0; sign < 2; sign++) {
                Bits x = {.u = inputs[i] | sign << 31};
                _mm_setcsr(control);
                Bits cand = {.f = fast_erff(x.f)};
                unsigned cf = _mm_getcsr() & STANDARD_MASK;
                int crt_cand = fetestexcept(FE_ALL_EXCEPT);
                _mm_setcsr(control);
                Bits ref = {.f = cr_erff(x.f)};
                unsigned rf = _mm_getcsr() & STANDARD_MASK;
                int crt_ref = fetestexcept(FE_ALL_EXCEPT);
                printf("probe %s x=%08" PRIx32 " cand=%08" PRIx32 "/%02x/crt%02x ref=%08" PRIx32 "/%02x/crt%02x\n",
                       names[mode], x.u, cand.u, cf, crt_cand, ref.u, rf, crt_ref);
            }
        }
    }
}

static int scan(void) {
    enum { CHUNK_BITS = 24, CHUNKS = 1 << (32 - CHUNK_BITS) };
    unsigned printed[4] = {0}, done[4] = {0};
    Counts total[4] = {0};
    #pragma omp parallel for schedule(dynamic)
    for (int batch = 0; batch < 4 * CHUNKS; batch++) {
        int mode = batch / CHUNKS;
        unsigned control = mode_start(mode);
        uint64_t first = (uint64_t)(batch % CHUNKS) << CHUNK_BITS;
        uint64_t end = first + (UINT64_C(1) << CHUNK_BITS);
        Counts counts = {0};
        for (uint64_t u = first; u < end; u++) {
            Bits x = {.u = (uint32_t)u};
            _mm_setcsr(control);
            Bits cand = {.f = fast_erff(x.f)};
            unsigned cf = _mm_getcsr() & STANDARD_MASK;
            _mm_setcsr(control);
            Bits ref = {.f = cr_erff(x.f)};
            unsigned rf = _mm_getcsr() & STANDARD_MASK;
            counts.candidate_flags[cf]++;
            counts.baseline_flags[rf]++;
            unsigned absbits = x.u & 0x7fffffffu;
            unsigned is_finite_nonzero = absbits - 1u < 0x7f7fffffu;
            unsigned is_snan = absbits - 0x7f800001u < 0x003fffffu;
            unsigned expected = (is_finite_nonzero * HW_INEXACT) | (is_snan * HW_INVALID);
            counts.candidate_invalid_or_inexact_wrong += (cf & (HW_INVALID | HW_INEXACT)) != expected;
            counts.baseline_invalid_or_inexact_wrong += (rf & (HW_INVALID | HW_INEXACT)) != expected;
            if (cf != rf || cand.u != ref.u) {
                unsigned diff = cf ^ rf;
                counts.flags_diff += cf != rf;
                counts.values_diff += cand.u != ref.u;
                counts.invalid_diff += !!(diff & HW_INVALID);
                counts.underflow_diff += !!(diff & HW_UNDERFLOW);
                counts.inexact_diff += !!(diff & HW_INEXACT);
                if (counts.flags_diff + counts.values_diff <= 8) {
                    #pragma omp critical
                    {
                        if (printed[mode] < 8) {
                            printed[mode]++;
                            printf("mismatch %s x=%08" PRIx32 " cand=%08" PRIx32 "/%02x ref=%08" PRIx32 "/%02x\n",
                                   names[mode], x.u, cand.u, cf, ref.u, rf);
                            fflush(stdout);
                        }
                    }
                }
            }
        }
        #pragma omp critical
        {
            Counts *t = &total[mode];
            t->flags_diff += counts.flags_diff;
            t->values_diff += counts.values_diff;
            t->invalid_diff += counts.invalid_diff;
            t->underflow_diff += counts.underflow_diff;
            t->inexact_diff += counts.inexact_diff;
            t->candidate_invalid_or_inexact_wrong += counts.candidate_invalid_or_inexact_wrong;
            t->baseline_invalid_or_inexact_wrong += counts.baseline_invalid_or_inexact_wrong;
            for (int i = 0; i < 64; i++) {
                t->candidate_flags[i] += counts.candidate_flags[i];
                t->baseline_flags[i] += counts.baseline_flags[i];
            }
            done[mode]++;
            if (done[mode] % 64 == 0) {
                printf("progress %s checked=%" PRIu64 " flags_diff=%" PRIu64 " values_diff=%" PRIu64 "\n",
                       names[mode], (uint64_t)done[mode] << CHUNK_BITS, t->flags_diff, t->values_diff);
                fflush(stdout);
            }
        }
    }
    int failed = 0;
    for (int mode = 0; mode < 4; mode++) {
        Counts *t = &total[mode];
        failed |= done[mode] != CHUNKS || t->flags_diff || t->values_diff ||
                  t->candidate_invalid_or_inexact_wrong || t->baseline_invalid_or_inexact_wrong;
        printf("result %s checked=%" PRIu64 " flags_diff=%" PRIu64 " values_diff=%" PRIu64
               " invalid_diff=%" PRIu64 " underflow_diff=%" PRIu64 " inexact_diff=%" PRIu64
               " cand_invalid_or_inexact_wrong=%" PRIu64 " ref_invalid_or_inexact_wrong=%" PRIu64 "\n",
               names[mode], (uint64_t)done[mode] << CHUNK_BITS, t->flags_diff, t->values_diff,
               t->invalid_diff, t->underflow_diff, t->inexact_diff, t->candidate_invalid_or_inexact_wrong,
               t->baseline_invalid_or_inexact_wrong);
        for (int i = 0; i < 64; i++)
            if (t->candidate_flags[i] || t->baseline_flags[i])
                printf("hist %s mask=%02x candidate=%" PRIu64 " baseline=%" PRIu64 "\n",
                       names[mode], i, t->candidate_flags[i], t->baseline_flags[i]);
    }
    return failed;
}

int main(int argc, char **argv) {
    check_mapping();
    if (argc == 2 && strcmp(argv[1], "probe") == 0) probe();
    else if (argc == 2 && strcmp(argv[1], "full") == 0) {
        printf("omp_max_threads=%d\n", omp_get_max_threads());
        fflush(stdout);
        return scan();
    } else return 2;
    return 0;
}
