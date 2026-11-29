// Reuse the audit's indirect call, XOR chain, clock, RNG and sample counts.
#define main native_compare_main
#include "native_compare.c"
#undef main

extern float control_identity(float);
extern float control_zero(float);

static void prepare_inputs(int all_exp) {
    uint32_t state = 0x743e2851u;
    for (unsigned i = 0; i < samples; ++i) {
        uint32_t r = random_word(&state);
        uint32_t sign = (i / 255u % 2u) << 31;
        inputs[i] = all_exp ? (Bits){.u = sign | ((i % 255u) << 23) | (r & 0x7fffffu)}.f
                            : (float)(r >> 8) * 0x1p-21f - 4.0f;
    }
    for (unsigned i = samples; i > 1; --i) {
        unsigned j = random_word(&state) % i;
        float tmp = inputs[i - 1];
        inputs[i - 1] = inputs[j];
        inputs[j] = tmp;
    }
}

// Each function must encounter the same sequence on every lap, including the
// controls, which return different bits from erf. Switch masks outside timing.
static double measure(Kernel fn, int latency, const uint32_t mask[samples]) {
    if (latency) memcpy(masks, mask, sizeof masks);
    double ns = time_kernel(fn, latency);
    if (latency && sink != (Bits){.f = inputs[0]}.u) {
        fputs("latency chain did not return to the first input\n", stderr);
        exit(1);
    }
    return ns;
}

static void compare(int round, int all_exp, int latency, int zero) {
    Kernel control = zero ? control_zero : control_identity;
    const char *name = zero ? "zero" : "identity";
    const char *distribution = all_exp ? "all-finite-exp" : "uniform[-4,4)";
    const char *metric = latency ? "latency" : "throughput";
    uint32_t current_mask[samples], control_mask[samples];
    for (int i = 0; i < samples; ++i) {
        uint32_t next = (Bits){.f = inputs[(i + 1) % samples]}.u;
        uint32_t result = (Bits){.f = fast_erff(inputs[i])}.u;
        uint32_t expected = zero ? 0u : (Bits){.f = inputs[i]}.u;
        if (result != (Bits){.f = cr_erff(inputs[i])}.u ||
            expected != (Bits){.f = control(inputs[i])}.u) {
            fprintf(stderr, "unexpected seed result at sample %d\n", i);
            exit(1);
        }
        current_mask[i] = result ^ next;
        control_mask[i] = expected ^ next;
    }

    double current[pairs], dummy[pairs], ratio[pairs];
    measure(fast_erff, latency, current_mask);
    measure(control, latency, control_mask);
    for (int i = 0; i < pairs; ++i) {
        int control_first = (i + round) & 1;
        if (control_first) dummy[i] = measure(control, latency, control_mask);
        current[i] = measure(fast_erff, latency, current_mask);
        if (!control_first) dummy[i] = measure(control, latency, control_mask);
        ratio[i] = current[i] / dummy[i];
    }
    for (int i = 0; i < pairs; ++i)
        printf("pair round=%d control=%s distribution=%s metric=%s pair=%d"
               " current_ns=%.6f control_ns=%.6f current_over_control=%.6f\n",
               round, name, distribution, metric, i + 1, current[i], dummy[i], ratio[i]);
    qsort(current, pairs, sizeof *current, order_double);
    qsort(dummy, pairs, sizeof *dummy, order_double);
    qsort(ratio, pairs, sizeof *ratio, order_double);
    printf("median round=%d control=%s distribution=%s metric=%s"
           " current_ns=%.6f control_ns=%.6f current_over_control=%.6f\n",
           round, name, distribution, metric, current[pairs / 2], dummy[pairs / 2], ratio[pairs / 2]);
}

int main(void) {
    set_mode(FE_TONEAREST);
    puts("identity and zero are call-overhead controls only; neither computes erf");
    printf("clock=CLOCK_MONOTONIC unit=ns/call mode=RN inputs=%d laps=%d alternating_pairs=%d\n",
           samples, laps, pairs);
    for (int round = 1; round <= 6; ++round) {
        for (int all_exp = 0; all_exp < 2; ++all_exp) {
            prepare_inputs(all_exp);
            for (int latency = 1; latency >= 0; --latency)
                for (int k = 0; k < 2; ++k)
                    compare(round, all_exp, latency, (k + round - 1) & 1);
        }
    }
    return 0;
}
