# Portable binary32 erf for CORE-MATH

The candidate replaces `src/binary32/erf/erff.c` and exports `float cr_erff(float)`. Its MIT license is in the source file. The existing upstream Makefile, MPFR reference and test driver can be used directly. The archive retains its `fast_erff` entry point. The export script changes only that definition's name. [Upstream base](https://gitlab.inria.fr/core-math/core-math/-/tree/b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f) · [Upstream test and floating-point conventions](https://gitlab.inria.fr/core-math/core-math/-/blob/b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f/README.md)

## Implementation

The hot path approximates `erf(x)/x` with a degree-seven polynomial in `x²`. For inputs in `2 ≤ |x| < 4` whose binary64 approximation is near a binary32 rounding boundary, a degree-22 polynomial approximates `erfc(|x|)` around 3. Both paths use standard C scalar arithmetic and explicit `fma`. The 216 double table entries occupy 1,728 bytes. The calculation assumes IEEE binary32, binary64 and evaluation at the declared precision. On CPUs without hardware FMA the compiler may use the system's C99 `fma` and `fmaf`. [Kernel](fast_erff.c) · [Recreate the coefficients](erff-audit/refinement/coefficients.py)

For the input magnitudes with bits `0x00716fe2`, upward rounding of the positive input and downward rounding of the negative input produce the signed minimum normal with inexact alone under CORE-MATH's after-rounding rule. The portable kernel uses a normal inexact addition to detect those two cases. This preserves pre-existing sticky flags and avoids the extra underflow observed in the upstream baseline on Arm. Other rounding directions use the normal conversion path. Defining `CORE_MATH_SUPPORT_ERRNO` selects the optional `ERANGE` handling. [Native boundary observations](evidence/portable/arm64.log)

## Reproduce

Run from the root of this repository in a Linux shell with GCC, GNU Make, Python, MPFR and GMP development headers installed.

```sh
git clone https://gitlab.inria.fr/core-math/core-math.git build/core-math
git -C build/core-math checkout --detach b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f
python3 erff-audit/export_upstream.py build/core-math/src/binary32/erf/erff.c
git -C build/core-math diff -- src/binary32/erf/erff.c > build/erff.patch
git -C build/core-math apply --check --cached ../erff.patch
(
  cd build/core-math
  EXTRA_CFLAGS="-ffp-contract=off -DCORE_MATH_SUPPORT_ERRNO -DCORE_MATH_CHECK_INEXACT" ./check.sh --exhaustive erff
)
```

The upstream driver runs all four modes unless a rounding mode is selected. For a shorter integration check, the workflow builds the unmodified upstream oracle and calls its `doit` assertion on 66,750 selected inputs per mode. This includes exponent strata, both signs at polynomial transitions, the underflow boundary, and NaNs. [Upstream checker](https://gitlab.inria.fr/core-math/core-math/-/blob/b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f/src/binary32/support/check_exhaustive.c) · [Selected inputs](erff-audit/upstream_cases.c)

The native Arm workflow also checks all 2³² inputs per mode against the pinned baseline, recording raw return-bit, flag and errno differences. It checks the candidate flags and errno against the expected exception classes and reports any extra underflow in the baseline separately. The optional emulator test needs Zig, Unicorn, LIEF and gmpy2. [Workflow](.github/workflows/portable.yml) · [Native differential test](erff-audit/native_compare.c) · [AArch64 emulator test](erff-audit/portable_arm.py)

## Measurements

The Neoverse-N2 run used Ubuntu 24.04, GCC 13.3.0 and MPFR 4.2.1. The paired benchmark used monotonic nanoseconds per call, one pinned CPU, a dependency chain for latency, and independent calls for throughput. Both kernels used the same compiler options. A separate run of the official `perf.sh` used the upstream distribution, 20 trials and its Arm counter timer. That timer reports virtual-counter ticks scaled by the integer factor `1000000000 / CNTFRQ_EL0`. Its minimum times were 12.583 vs. 11.013 for latency and 4.984 vs. 3.721 for throughput (upstream vs. candidate). [GitHub Actions run](https://github.com/EvanZhu0721/fast-erff/actions/runs/46164810931) · [Selected output](evidence/portable/arm64.log)

The Ryzen 9 9950X run used Windows x64, UCRT64 GCC 16.1.0 and MPFR 4.2.2. The locked verifier, golden direct comparison and independent exception audit all passed in four modes, for both the strict and stock builds. The original performance gate passed in 3 of 6 strict rounds and 9 of 12 stock rounds. Additional builds for `-march=native` and `-march=core2` each passed the upstream MPFR sample with `-ffp-contract=on` and `off`, including optional inexact and errno checks. With both kernels built for Core 2 and contraction disabled, the four full-domain comparisons also matched bit for bit on the Ryzen host. [Windows results](evidence/portable/windows.log)

The unmodified upstream `check_exhaustive.c` and `erff_mpfr.c` also ran to completion on Windows against the exported candidate. Both optional checks were enabled with contraction off. Each rounding mode covered all binary32 inputs and printed `all ok` with exit code zero. [Build commands and four process outputs](evidence/portable/upstream-exhaustive.log)
