/*
 * Copyright (c) 2026 EvanZhu0721
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

// Scalar erf for IEEE 754 binary32, evaluated in binary64.
// Range handling was informed by CORE-MATH's cr_erff (Alexei Sibidanov).
#include <math.h>
#include <stdint.h>
#ifdef CORE_MATH_SUPPORT_ERRNO
#include <errno.h>
#endif

#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic ignored "-Wunknown-pragmas"
#endif
#pragma STDC FENV_ACCESS ON

typedef union { float value; uint32_t bits; } FloatBits;
typedef union { double value; uint64_t bits; } DoubleBits;

// Row i approximates erf(x)/x as a degree-seven polynomial in x^2.
// The first row covers [0, 9/16). It fixes the constant at 2/sqrt(pi)
// and interpolates the remaining quotient in x^2. Subsequent rows use
// eight mantissa bins per octave and interpolate erf(x)/x directly.
// In memory, the powers are ordered 0, 2, 1, 3, 4, 6, 5, 7.
#if __STDC_VERSION__ >= 201112L
_Alignas(64)
#endif
static const double segment[][8] = {
    {0x1.20dd750429b6dp+0, 0x1.ce2f219f0b0efp-4, -0x1.812746b0375e1p-2, -0x1.b82ce21bdb1c2p-6, 0x1.565b83b976c74p-8, 0x1.f69720e4c3775p-14, -0x1.c018e399221ccp-11, -0x1.bb8cdba9474e2p-17},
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

// Chebyshev interpolation of erfc(t + 3) on -1 <= t <= 1.
// Each block of eight stores the even powers first, then the odd powers.
static const double tail[24] = {
    0x1.729df6503422ap-16, 0x1.b60d5e974caf0p-12, 0x1.11c85b1e91118p-10, 0x1.82f235b016b32p-11,
    -0x1.2408e9ba32a09p-13, -0x1.9db74b1d29715p-11, -0x1.0a7b55461da8fp-10, -0x1.998b47e2c5604p-12,
    0x1.1aa5e241dd670p-13, -0x1.05ff3a60424c3p-16, -0x1.96c636b0c7784p-19, 0x1.e5e16f5f7448cp-22,
    -0x1.d2a324d7ddc40p-17, 0x1.6a2c195b89989p-17, -0x1.08b8b962e2774p-23, -0x1.6458bed378144p-23,
    0x1.42d55e2e9bd0ep-27, -0x1.9d7d1134db6d6p-28, 0x1.085c3ac2307eap-31, -0x1.46569f254422ep-37,
    0x1.052dd99b60a72p-26, 0x1.04421687095cap-32, -0x1.af36bc3bd8594p-34, 0.0
};
#if __STDC_VERSION__ >= 201112L
_Static_assert(sizeof(segment) + sizeof(tail) <= 2048, "erff table budget exceeded");
#endif

static inline double tail_pair(int i, double t, double t8) {
    double q0 = fma(t, tail[i + 4], tail[i]);
    double q1 = fma(t, tail[i + 12], tail[i + 8]);
    double q2 = fma(t, tail[i + 20], tail[i + 16]);
    return fma(t8, fma(t8, q2, q1), q0);
}

#if defined(__GNUC__)
__attribute__((noinline))
#endif
static float refine_tail(uint32_t bits) {
    float x = (FloatBits){.bits = bits}.value;
    double t = (double)fabsf(x) - 3.0;
    double t2 = t * t;
    double t4 = t2 * t2;
    double t8 = t4 * t4;
    double low = fma(t4, tail_pair(2, t, t8), tail_pair(0, t, t8));
    double high = fma(t4, tail_pair(3, t, t8), tail_pair(1, t, t8));
    double q = fma(t2, high, low);
    return (float)copysign(1.0 - q, (double)x);
}

float fast_erff(float x) {
    uint32_t bits = (FloatBits){.value = x}.bits;
    uint32_t mag = bits & 0x7fffffffu;
    // The linear term suffices for |x| < 2^-26, including subnormals.
    if (mag < 0x32800000u) {
        // At the last tiny input, rounding away from zero reaches the normal
        // range before the exponent limit is applied. Raise only inexact there,
        // including on machines that detect tininess before rounding.
        if (mag == 0x00716fe2u) {
            float unit = copysignf(1.0f, x);
            if (fabsf(unit + x) > 1.0f) return copysignf(0x1p-126f, x);
        }
#ifdef CORE_MATH_SUPPORT_ERRNO
        if (mag != 0 && mag <= 0x00716fe2u) errno = ERANGE;
#endif
        return (float)((double)x * 0x1.20dd750429b6dp+0);
    }
    if (mag >= 0x40800000u) {
        float unit = copysignf(1.0f, x);
        // Round the signed interior value ±(1 - 2^-26) in a single operation.
        if (mag < 0x7f800000u) return fmaf(unit, -0x1p-26f, unit);
        if (mag != 0x7f800000u) return x + x;
        return unit;
    }
    // Eight mantissa bins per octave from 1/2 upward. Smaller inputs use row zero.
    uint32_t row = (mag - 0x3f000000u) >> 20;
    const double *p = segment[row & -(uint32_t)(mag >= 0x3f000000u)];
    double z = (double)x;
    double t = z * z;
    double s = t * t;

    // Group terms under factors x and x^5, both independent of the table lookup.
    double t4 = s * s;
    double z5 = s * z;
    double even = fma(t4, fma(t, p[6], p[4]), fma(t, p[2], p[0]));
    double odd = fma(t4, fma(t, p[7], p[5]), fma(t, p[3], p[1]));
    DoubleBits result = {.value = fma(z5, odd, even * z)};
    // Only the [2, 4) magnitude range needs extra precision near a rounding boundary.
    uint32_t near_boundary = ((uint32_t)result.bits + 32768u) & 0xfffffffu;
    if (near_boundary < 65536u && mag >= 0x40000000u)
        return refine_tail(bits);
    return (float)result.value;
}
