# Portable binary32 erf for CORE-MATH

The candidate replaces `src/binary32/erf/erff.c` and exports `float cr_erff(float)`. Its MIT license is in the source file. The existing upstream Makefile, MPFR reference and test driver can be used directly. The archive retains its `fast_erff` entry point. The export script changes only that definition's name. [Upstream base](https://gitlab.inria.fr/core-math/core-math/-/tree/b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f) · [Upstream test and floating-point conventions](https://gitlab.inria.fr/core-math/core-math/-/blob/b464d7d0280f4c5091b8d2fff80b6cb03ab1d37f/README.md)

## Implementation

The hot path approximates `erf(x)/x` with a degree-seven polynomial in `x²`. For inputs in `2 ≤ |x| < 4` whose binary64 approximation is near a binary32 rounding boundary, a degree-22 polynomial approximates `erfc(|x|)` around 3. Both paths use standard C scalar arithmetic and explicit `fma`. The 216 double table entries occupy 1,728 bytes. The calculation assumes IEEE binary32, binary64 and evaluation at the declared precision. On CPUs without hardware FMA the compiler may use the system's C99 `fma` and `fmaf`. [Kernel](fast_erff.c) · [Recreate the coefficients](erff-audit/refinement/coefficients.py)

The range handling follows the approach used by Alexei Sibidanov in CORE-MATH. The candidate uses separately generated coefficients and a different polynomial evaluation. Commit `43d60cd` changes row selection and passes the original binary32 bits to the rare refinement. In the Windows x64 object the hot function saves one nonvolatile SIMD register. The original portable build saved two.

For the input magnitudes with bits `0x00716fe2`, upward rounding of the positive input and downward rounding of the negative input produce the signed minimum normal with inexact alone under CORE-MATH's after-rounding rule. The portable kernel uses a normal inexact addition to detect those two cases. This preserves pre-existing sticky flags and avoids the extra underflow observed in the upstream baseline on Arm. Other rounding directions use the normal conversion path. Defining `CORE_MATH_SUPPORT_ERRNO` selects the optional `ERANGE` handling. [Native boundary observations](evidence/free/arm64.log)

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

On Neoverse-N2 (Ubuntu 24.04, GCC 13.3.0), the official `perf.sh` timing minima for upstream and candidate were 12.592 and 10.697 for latency, and 4.987 and 3.685 for throughput. The Arm timer scales virtual-counter ticks by the integer factor `1000000000 / CNTFRQ_EL0`. The native paired benchmark instead reports monotonic nanoseconds per call. Compared on the same runner with the previous portable kernel, the six-round median speedup on the core latency chain was 1.043x. [GitHub Actions](https://github.com/EvanZhu0721/fast-erff/actions/runs/46170417533) · [Arm results](evidence/free/arm64.log)

On the Ryzen 9 9950X (Windows x64, UCRT64 GCC 16.1.0), the locked strict benchmark took 34.62 reference TSC ticks per core-interval dependency-chain call and 7.59 per independent call, compared with 40.22 and 8.74 for CORE-MATH. These are medians of six process medians. The original all-metric performance gate passed in 2/6 strict rounds and 0/12 stock rounds. A second preassigned set of six strict processes after exhaustive testing passed in 4/6 rounds. The updated kernel and `dcbd452` also ran head to head with the two argument orders exchanged. Core throughput speedups were 1.141x and 1.132x after expressing both orders as previous time divided by updated time. [Windows results](evidence/free/windows.log) · [Both timing orders](evidence/free/previous.log) · [Repeat and same-function control](evidence/free/repeat.log)

In a six-pair follow-up on logical CPU 4, adding a floating-point worker on its SMT sibling (CPU 5) reduced the median core throughput speedup from 1.167x to 1.018x. The median of the six within-process p10s moved from 1.157x to 0.999x. This reproduces a way to miss the original gate. Scheduler traces were unavailable for the initial rounds. [SMT experiment](evidence/free/smt.log)

For strict and stock x86 builds, the locked verifier, independent baseline comparison and exception audit each covered all FP32 bit patterns in all four modes. The `-march=core2 -ffp-contract=off` builds also matched across the entire domain on the Ryzen host. The exported implementation passed the official MPFR sample for both `-march=native` and `-march=core2`, with contraction on and off. The official checker and MPFR oracle also completed exhaustive verification with contraction off and both optional checks enabled. [Builds and differential tests](evidence/free/windows.log) · [Upstream MPFR output](evidence/free/upstream-exhaustive.log)
