"""Run the locked Windows benchmark on a pair of identical DLLs as a call-cost control.

From the repository root: python erff-audit/windows_call_controls.py 4 20
The two diagnostic controls compute no erf. They are never used as accuracy references.
"""
import argparse
import ctypes
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
build = root / "build" / "windows-call-controls"
toolbin = Path("C:/msys64/ucrt64/bin")
flags = ["-O3", "-fno-fast-math", "-mfma", "-frounding-math"]
env = dict(os.environ, PATH=str(toolbin) + os.pathsep + os.environ["PATH"])


def compile_in(directory, tool, *args):
    subprocess.run([toolbin / tool, *flags, *args], cwd=directory, env=env, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cpu", nargs="+", type=int, help="logical processors to measure")
    args = parser.parse_args()
    build.mkdir(parents=True, exist_ok=True)
    verifier = os.path.relpath(root / "verify_erff.cpp", build)
    compile_in(build, "g++.exe", "-std=c++20", verifier, "-lmpfr", "-lgmp", "-o", "verify.exe")

    reference = subprocess.check_output(["git", "show", "89eeb28:fast_erff.c"], cwd=root)
    sources = {
        "identity": b"float fast_erff(float x) { return x; }\n",
        "zero": b"float fast_erff(float x) { (void)x; return 0.0f; }\n",
        "reference": reference,
    }
    for label, source in sources.items():
        directory = build / label
        (directory / "build").mkdir(parents=True, exist_ok=True)
        for dll, symbol in [("candidate", b"fast_erff"), ("coremath", b"cr_erff")]:
            (directory / "kernel.c").write_bytes(source.replace(b"float fast_erff(", b"float " + symbol + b"("))
            compile_in(directory, "gcc.exe", "-shared", "kernel.c", "-o", "build/" + dll + ".dll")

    kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel.GetCurrentProcess.restype = ctypes.c_void_p
    kernel.SetProcessAffinityMask.argtypes = (ctypes.c_void_p, ctypes.c_size_t)
    for cpu in args.cpu:
        if not kernel.SetProcessAffinityMask(kernel.GetCurrentProcess(), 1 << cpu):
            raise ctypes.WinError(ctypes.get_last_error())
        for round_index in range(6):
            order = list(sources) if round_index % 2 == 0 else list(reversed(sources))
            for label in order:
                print(f"cpu={cpu} round={round_index + 1} identical={label}", flush=True)
                result = subprocess.run([build / "verify.exe", "bench"], cwd=build / label,
                                        env=env, capture_output=True, text=True,
                                        creationflags=subprocess.HIGH_PRIORITY_CLASS)
                print(result.stdout, end="")
                # Identical operands typically miss the verifier's 1.05x improvement gate.
                if (result.returncode not in (0, 1) or result.stdout.count("paired speedup") != 4
                        or f"pinned logical CPU {cpu}," not in result.stdout):
                    sys.exit(result.stderr or "incomplete calibration")


if __name__ == "__main__":
    main()
