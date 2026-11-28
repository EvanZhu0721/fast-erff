/* Run the pinned upstream checker's MPFR and fenv assertions on selected inputs.
   Build with its binary32/support and binary32/erf directories on the include path. */
#define main core_math_exhaustive_main
#include "check_exhaustive.c"
#undef main

int main(void)
{
    static const uint32_t boundaries[] = {
        0, 1, 0x00716fe2, 0x00800000, 0x32800000, 0x3f100000,
        0x40000000, 0x40800000, 0x7f7fffff, 0x7f800000, 0x7fbfffff,
        0x7fc00000, 0x7fffffff
    };
    check_underflow_before();
    for (rnd = 0; rnd < 4; ++rnd) {
        uint32_t state = 0xacf38e17;
        unsigned count = 0;
        for (unsigned i = 0; i < sizeof boundaries / sizeof boundaries[0]; ++i) {
            for (int d = -16; d <= 16; ++d) {
                uint32_t magnitude = boundaries[i] + (uint32_t)d;
                if (magnitude > 0x7fffffff) continue;
                doit(magnitude);
                doit(magnitude | 0x80000000);
                count += 2;
            }
        }
        for (unsigned slice = 0x3f0; slice <= 0x408; ++slice) {
            for (int d = -4; d <= 4; ++d) {
                uint32_t magnitude = (slice << 20) + (uint32_t)d;
                doit(magnitude);
                doit(magnitude | 0x80000000);
                count += 2;
            }
        }
        for (unsigned i = 0; i < 65536; ++i) {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            doit(((i & 255u) << 23) | (state & 0x807fffffu));
            ++count;
        }
        printf("upstream MPFR sample mode=%d calls=%u passed\n", rnd, count);
    }
    return 0;
}
