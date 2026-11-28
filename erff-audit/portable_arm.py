"""Run the published C kernel as AArch64 machine code under Unicorn.

Requires Zig on PATH and the Python packages unicorn, lief and gmpy2.
From the repository root, run: python erff-audit/portable_arm.py
"""

from pathlib import Path
from random import Random
import struct
import subprocess
import tempfile

import gmpy2 as mp
import lief
import unicorn
from unicorn import arm64_const as arm


ROOT = Path(__file__).resolve().parents[1]
U32 = struct.Struct("<I")
F32 = struct.Struct("<f")
MODES = (("RN", mp.RoundToNearest), ("RU", mp.RoundUp),
         ("RD", mp.RoundDown), ("RZ", mp.RoundToZero))


def inputs():
    # Branch boundaries, bin transitions, subnormal outputs, NaNs and infinities.
    magnitudes = {0, 1, 0x7FBFFFFF, 0x7FFFFFFF}
    boundaries = [0x00716FE2, 0x00800000, 0x32800000, 0x407AD444,
                  0x40800000, 0x7F800000, 0x7FC00000]
    boundaries.extend(range(0x3F000000, 0x40800000, 0x100000))
    for boundary in boundaries:
        magnitudes.update(range(boundary - 3, boundary + 4))

    # In each eighth of [2,4), erf(x) at these inputs is very close to a
    # binary32 value or midpoint, exercising the tail refinement.
    magnitudes.update([0x40041E6A, 0x40104F1B, 0x4023917E, 0x40307659,
                       0x4041EB76, 0x405237C0, 0x4061EF3A, 0x4071FAAA])
    random = Random(0xE2FF)
    for _ in range(4096):
        magnitudes.add(random.randrange(0x80000000))
        magnitudes.add(random.randrange(0x3F000000, 0x40800000))
    return [m | sign for m in sorted(magnitudes) for sign in (0, 0x80000000)]


def build_and_load(directory):
    elf_path = Path(directory) / "erff"
    cc = ["zig", "cc", "-target", "aarch64-linux-musl"]
    subprocess.run([*cc, "-std=c99",
                    "-O3", "-fno-fast-math", "-frounding-math", "-ffp-contract=off",
                    "-fno-math-errno", "-c", ROOT / "fast_erff.c", "-o", "erff.o"],
                   cwd=directory, check=True)
    subprocess.run([*cc, "-static", "-no-pie", "-nostdlib", "-Wl,-e,fast_erff",
                    "erff.o", "-o", elf_path],
                   cwd=directory, check=True)
    elf = lief.parse(str(elf_path))
    segments = [s for s in elf.segments if s.type == lief.ELF.Segment.TYPE.LOAD]
    first = min(s.virtual_address for s in segments) & ~4095
    stop = (max(s.virtual_address + s.virtual_size for s in segments) + 4095) & ~4095
    cpu = unicorn.Uc(unicorn.UC_ARCH_ARM64, unicorn.UC_MODE_ARM)
    cpu.mem_map(first, stop - first + 65536)
    for segment in segments:
        cpu.mem_write(segment.virtual_address, bytes(segment.content))
    cpu.reg_write(arm.UC_ARM64_REG_SP, stop + 65536)
    return cpu, elf.entrypoint, stop


def expected(bits, context):
    magnitude = bits & 0x7FFFFFFF
    if magnitude > 0x7F800000:
        # FPCR.DN=0 preserves sign and payload and quiets signaling NaNs.
        return bits | 0x00400000, int(magnitude < 0x7FC00000)
    value = F32.unpack(U32.pack(bits))[0]
    x = mp.mpfr(value)
    context.clear_flags()
    rounded = mp.erf(x)
    # The target is the reference's after-rounding tininess convention.
    # Read MPFR's flags before converting the binary32 value for comparison.
    flags = (0x10 if context.inexact else 0) | (0x08 if context.underflow else 0)
    result = U32.unpack(F32.pack(float(rounded)))[0]
    return result, flags


def main():
    patterns = inputs()
    zig = subprocess.check_output(["zig", "version"], text=True).strip()
    print(f"AArch64 emulation | Zig {zig} | Unicorn {unicorn.__version__} | {mp.mpfr_version()}")
    print("Default errno configuration, FPCR.FZ=0, FPCR.DN=0, five standard FPSR flags")
    with tempfile.TemporaryDirectory() as directory:
        cpu, entry, stop = build_and_load(directory)
    passed = True
    for mode, (name, rounding) in enumerate(MODES):
        cpu.reg_write(arm.UC_ARM64_REG_FPCR, mode << 22)
        value_errors = flag_errors = 0
        with mp.context(mp.ieee(32), round=rounding) as context:
            for bits in patterns:
                cpu.reg_write(arm.UC_ARM64_REG_S0, bits)
                cpu.reg_write(arm.UC_ARM64_REG_LR, stop)
                cpu.reg_write(arm.UC_ARM64_REG_FPSR, 0)
                cpu.emu_start(entry, stop)
                value = cpu.reg_read(arm.UC_ARM64_REG_S0)
                flags = cpu.reg_read(arm.UC_ARM64_REG_FPSR) & 0x1F
                ref, ref_flags = expected(bits, context)
                if (value, flags) != (ref, ref_flags) and value_errors + flag_errors < 8:
                    print(f"{name} x={bits:08x} actual={value:08x}/{flags:02x} "
                          f"expected={ref:08x}/{ref_flags:02x}")
                value_errors += value != ref
                flag_errors += flags != ref_flags
        print(f"{name} inputs={len(patterns)} value_errors={value_errors} flag_errors={flag_errors}")
        passed &= value_errors == flag_errors == 0
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
