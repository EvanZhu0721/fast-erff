#include <immintrin.h>
#include <stdint.h>

#pragma STDC FENV_ACCESS ON

typedef union { float value; uint32_t bits; } FloatBits;
typedef union { double value; uint64_t bits; } DoubleBits;

// Row i approximates erf(x)/x as a degree-seven polynomial in x^2.
// Each octave has eight mantissa bins. The first row extends down to zero.
// Coefficients use Chebyshev interpolation in x^2 on each row's interval.
// In memory, the powers are ordered 0, 2, 1, 3, 4, 6, 5, 7 for paired FMAs.
static const double __attribute__((aligned(64))) segment[][8] = {
    {0x1.20dd750429b6dp+0, 0x1.ce2f21a015bdfp-4, -0x1.812746b03787dp-2, -0x1.b82ce2f068378p-6, 0x1.565bc0560c5d5p-8, 0x1.f879e8fa658e9p-14, -0x1.c0288bf304facp-11, -0x1.d1bd2a983f8a5p-17},
    {0x1.20dd75042821ep+0, 0x1.ce2f214836831p-4, -0x1.812746af1a2c8p-2, -0x1.b82cd38b46311p-6, 0x1.565a165eb5dedp-8, 0x1.f41d1f20560c0p-14, -0x1.bfef97f7783cbp-11, -0x1.ac058a19d1e67p-17},
    {0x1.20dd750424db9p+0, 0x1.ce2f20d50ed5cp-4, -0x1.812746ad3fe19p-2, -0x1.b82cc3fdcc7eap-6, 0x1.5658d34fb953dp-8, 0x1.f267cce063b9dp-14, -0x1.bfd018b88c9f7p-11, -0x1.a1d7cb735014fp-17},
    {0x1.20dd75041bebep+0, 0x1.ce2f1fe5ffb55p-4, -0x1.812746a8d6db4p-2, -0x1.b82ca7d6a8875p-6, 0x1.5656d57b25c2ep-8, 0x1.f05b8093ead31p-14, -0x1.bfa4c4c73bf13p-11, -0x1.97359fc5c11acp-17},
    {0x1.20dd7503ef83ap+0, 0x1.ce2f1c8f6c176p-4, -0x1.812746964222ep-2, -0x1.b82c5260e4870p-6, 0x1.5651b221f2d88p-8, 0x1.ec8795931574ap-14, -0x1.bf45ac09a45ecp-11, -0x1.86449415cc264p-17},
    {0x1.20dd7502e3614p+0, 0x1.ce2f0f67d6eb6p-4, -0x1.8127463baada2p-2, -0x1.b82b41e84d98ep-6, 0x1.56446da07229dp-8, 0x1.e606b90996532p-14, -0x1.be7e96ae1483ap-11, -0x1.6ee2a32054005p-17},
    {0x1.20dd74fe37fd4p+0, 0x1.ce2ee89bb310fp-4, -0x1.812744f3186a0p-2, -0x1.b828b4c6d7a05p-6, 0x1.562a98223f51ap-8, 0x1.ddaf649f37fc4p-14, -0x1.bd43e1deb6b04p-11, -0x1.5691205ad5772p-17},
    {0x1.20dd74ec596bep+0, 0x1.ce2e8291628c7p-4, -0x1.812740e07fc99p-2, -0x1.b8232587011a3p-6, 0x1.55fbf884a747bp-8, 0x1.d35f84b88ad4fp-14, -0x1.bb6db30c3f0e8p-11, -0x1.3db346c2302b9p-17},
    {0x1.20dd74b02db98p+0, 0x1.ce2d8ece13b56p-4, -0x1.81273553100f6p-2, -0x1.b817f71024473p-6, 0x1.55ad0cef0b359p-8, 0x1.c7055a616835ap-14, -0x1.b8d012d41c6a4p-11, -0x1.24a7fbd4fe835p-17},
    {0x1.20dd73fa7bffcp+0, 0x1.ce2b7662eabb1p-4, -0x1.8127178a8a6b0p-2, -0x1.b802f7aea35cbp-6, 0x1.552e9c8888b42p-8, 0x1.b8a0c93badd95p-14, -0x1.b53d0a74df86fp-11, -0x1.0bc7989c6bb06p-17},
    {0x1.20dd720718332p+0, 0x1.ce272af71b644p-4, -0x1.8126d0d86c981p-2, -0x1.b7ddd0bd195eep-6, 0x1.546d853c144aep-8, 0x1.a843987639b8ap-14, -0x1.b0873024c675ep-11, -0x1.e6c43079a8089p-18},
    {0x1.20dd6d16d5bc2p+0, 0x1.ce1ee5c383960p-4, -0x1.812634bcd1e03p-2, -0x1.b79f6e3a2a4f3p-6, 0x1.5352d9295eb8bp-8, 0x1.9610b0f806970p-14, -0x1.aa846fd509c8dp-11, -0x1.b77b6cb606caep-18},
    {0x1.20dd571d7b17bp+0, 0x1.ce045fc36b65bp-4, -0x1.8123e74306daep-2, -0x1.b6f55d1afb2ccp-6, 0x1.50c33afb20075p-8, 0x1.776be3bd463c6p-14, -0x1.9ea5155d1ba47p-11, -0x1.7389696064567p-18},
    {0x1.20dce678f7eb8p+0, 0x1.cdab68ceb0a62p-4, -0x1.811a5c37ba62cp-2, -0x1.b527365c9242cp-6, 0x1.4b1e4ce6162b9p-8, 0x1.4adc81f64ad19p-14, -0x1.8966d357a1128p-11, -0x1.23297ce87fa9ap-18},
    {0x1.20db4926ad29ep+0, 0x1.ccd36e77381f8p-4, -0x1.80fddeda9b75ap-2, -0x1.b197534663ef0p-6, 0x1.42125cf583700p-8, 0x1.1bd1119714dacp-14, -0x1.6dc2712a86ec6p-11, -0x1.bcb5ae5367eecp-19},
    {0x1.20d64c41a3c62p+0, 0x1.cb08d60ff6e02p-4, -0x1.80b4e3799a012p-2, -0x1.ab530da4d8af4p-6, 0x1.34e3f58696f01p-8, 0x1.d9b978cbf59e8p-15, -0x1.4c6b000406c38p-11, -0x1.4b1b932a02ce2p-19},
    {0x1.20c8fe7755e1dp+0, 0x1.c7a505ded5ebcp-4, -0x1.8010e6a0e5f29p-2, -0x1.a1572fe73f2c4p-6, 0x1.23375fc48eb2bp-8, 0x1.809f14818262ap-15, -0x1.26cdf0c2ea9eap-11, -0x1.e0f6c8f16ebbdp-20},
    {0x1.20a9c1a39cd67p+0, 0x1.c1d814d5a4143p-4, -0x1.7ec828a0047f0p-2, -0x1.92c31b5bb667fp-6, 0x1.0d32dfe9e1e3ep-8, 0x1.2fe521adc2fffp-15, -0x1.fdadde959dd93p-12, -0x1.54fb1791915a6p-20},
    {0x1.20682f990ddeep+0, 0x1.b8c3c1bf009b8p-4, -0x1.7c743655bcc4ep-2, -0x1.7f1023bd38a9cp-6, 0x1.e70a9176e3d24p-9, 0x1.d39cab0847f2bp-16, -0x1.ad3d674d63e98p-12, -0x1.d84c505001ef1p-21},
    {0x1.1feb973362490p+0, 0x1.aba43838a80e2p-4, -0x1.7898800e70714p-2, -0x1.663c89cd75538p-6, 0x1.ae9d8e167210dp-9, 0x1.5e9d92ee0c87ap-16, -0x1.6034264ef84d3p-12, -0x1.3fd1f2f0fcf89p-21},
    {0x1.1e7b764107e52p+0, 0x1.8f7cea0e5e48fp-4, -0x1.6ee2e458c8bd7p-2, -0x1.38c9f9cc490f8p-6, 0x1.5663888a32713p-9, 0x1.b17ad2d612f71p-17, -0x1.f26e044cbce6fp-13, -0x1.54a42bea15450p-22},
    {0x1.1a6af14a53b5ep+0, 0x1.5ae61a05b8a76p-4, -0x1.5896bc5adc5eap-2, -0x1.e752c15b1f179p-7, 0x1.d1ff3d0cfd602p-10, 0x1.a872d2ed10ff5p-18, -0x1.22099fc959178p-13, -0x1.154eb49d5cdc4p-23},
    {0x1.13014bf010e00p+0, 0x1.1b7a0e24f7d75p-4, -0x1.3782e08549d46p-2, -0x1.5fdb13ecaccf9p-7, 0x1.23ee938f3a6d7p-10, 0x1.81814944b76bfp-19, -0x1.36fcb37a8b3d3p-14, -0x1.a77fde0789062p-25},
    {0x1.08137d15bc686p+0, 0x1.b6891162e124cp-5, -0x1.0f17159c584fep-2, -0x1.dc904e2e7f37dp-8, 0x1.5646aa0d8c4b7p-11, 0x1.4af7a2c37f85ep-20, -0x1.38fb31786b1b9p-15, -0x1.34bc371e5b0f2p-26},
    {0x1.f50121fae5b14p-1, 0x1.4586bb8d9f91cp-5, -0x1.c9a6190ea1f7fp-3, -0x1.346470304fe55p-8, 0x1.7fb317310c207p-12, 0x1.12bcfb3ec46c4p-21, -0x1.2e7511e195b6bp-16, -0x1.b71d9131cd611p-28},
    {0x1.d774b52b9253cp-1, 0x1.d814a046034cdp-6, -0x1.7b2968a3091a1p-3, -0x1.85b5be56d8c89p-9, 0x1.a52471d032908p-13, 0x1.c3f07f1f974a0p-23, -0x1.1fa380a076d84p-17, -0x1.37ec5e5d5b2d3p-29},
    {0x1.ba2caa2a6bb61p-1, 0x1.54194fc7c0425p-6, -0x1.380f3f0bc0de5p-3, -0x1.ea9a061414ee2p-10, 0x1.ce91938c8e6ffp-14, 0x1.78c1ce83c0ee9p-24, -0x1.135a70e112d1dp-18, -0x1.c49ace7de2e8bp-31},
    {0x1.9ed15c40b57c4p-1, 0x1.ed0761afa1ab2p-7, -0x1.01706f56ef19dp-3, -0x1.383c4a2da0215p-10, 0x1.025c8d744e39fp-14, 0x1.43cbbc405a393p-25, -0x1.0dd64e7c71f6fp-19, -0x1.550e1244f6d9fp-32}
};

// For n = 2, 3, 4: high and low parts of erf(n), followed by erf'(n).
static const double anchor[3][3] = {
    {0x1.fd9ae142795e3p-1,  0x1.972801904b9a3p-56, 0x1.529b9e8cf9a1ep-6},
    {0x1.fffd1ac4135f9p-1,  0x1.eeafa1ecd6cefp-55, 0x1.2408e9ba3327fp-13},
    {0x1.ffffff7b91176p-1,  0x1.0b2865615db40p-56, 0x1.10b1488aeb235p-23}
};
static const double limit[2] = {0x1.ffffff8p-1, -0x1.ffffff8p-1};
_Static_assert(sizeof(segment) + sizeof(anchor) + sizeof(limit) <= 2048, "erff table budget exceeded");

// These sign operations compile to bit masks. The magnitude is still binary64
// when its sign is restored, so the final cast rounds in the caller's direction.
static __attribute__((noinline)) float refine(float x, double initial) {
    double a = __builtin_fabsf(x);
    if (a < 2.0) return (float)initial;
    int center = (int)(a + 0.5);
    double t = a - center;
    const double *p = anchor[center - 2];
    double q = -2 * center * t;
    double r = -2 * t * t;
    double previous = 0.0;
    double term = t * p[2];
    double delta = p[1] + term;
    // Differentiate erf''(x) = -2x erf'(x) to get successive Taylor terms.
    for (int k = 1; k < 32; ++k) {
        double next = (k*q*term + (k-1)*r*previous) / (k*(k+1));
        delta += next;
        previous = term;
        term = next;
    }
    DoubleBits y = {.value = p[0] + delta};
    double remainder = (p[0] - y.value) + delta;
    // A binary32 endpoint or midpoint has 28 trailing zero significand bits.
    if ((y.bits & 0xfffffffu) == 0 && remainder != 0.0)
        y.bits += remainder > 0.0 ? 1 : -1;
    return (float)__builtin_copysign(y.value, (double)x);
}

float fast_erff(float x) {
    uint32_t bits = (FloatBits){.value = x}.bits;
    uint32_t mag = bits & 0x7fffffffu;
    if (mag - 0x32800000u >= 0x40800000u - 0x32800000u) {
        if (mag >= 0x7f800000u) {
            if (mag != 0x7f800000u) return x + x;
            return __builtin_copysignf(1.0f, x);
        }
        // For |x| < 2^-26 the linear term suffices. For finite |x| >= 4,
        // a value strictly inside (1-2^-25, 1) rounds identically to erf(|x|).
        if (mag < 0x32800000u) return (float)((double)x * 0x1.20dd750429b6dp+0);
        return (float)limit[bits >> 31];
    }
    uint32_t slice = mag >> 20;
    const double *p = segment[(slice > 0x3ec ? slice : 0x3ec) - 0x3ec];
    double t = (double)x * x;
    double s = t * t;

    // Each lane evaluates terms of one scalar polynomial. Apply x and x^5
    // to the two lanes separately, so x^5 can be formed during the table lookup.
    __m128d low = _mm_fmadd_pd(_mm_set1_pd(t), _mm_load_pd(p + 2), _mm_load_pd(p));
    __m128d high = _mm_fmadd_pd(_mm_set1_pd(t), _mm_load_pd(p + 6), _mm_load_pd(p + 4));
    __m128d pair = _mm_fmadd_pd(_mm_set1_pd(s*s), high, low);
    double even = _mm_cvtsd_f64(pair);
    double odd = _mm_cvtsd_f64(_mm_unpackhi_pd(pair, pair));
    DoubleBits result = {.value = __builtin_fma(s*x, odd, even*x)};
    // Test the distance in binary64 significand units to a binary32 rounding
    // boundary. Both endpoints of this window were checked over all inputs.
    if ((((uint32_t)result.bits + 32768u) & 0xfffffffu) < 65536u)
        return refine(x, result.value);
    return (float)result.value;
}
