"""Run with Python on Windows with the MSYS2 UCRT64 toolchain and MPFR."""
import argparse
import os
import subprocess
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--build-only", action="store_true")
    group.add_argument("--scan-only", action="store_true")
    parser.add_argument("--toolbin", type=Path, default=Path("C:/msys64/ucrt64/bin"))
    args = parser.parse_args()

    script = Path(__file__).resolve().parent
    root = script.parent.parent
    build = root / "build" / "erff-cold-final"
    build.mkdir(parents=True, exist_ok=True)
    toolbin = args.toolbin.resolve()
    env = dict(os.environ, PATH=str(toolbin) + os.pathsep + os.environ["PATH"])
    flags = ["-O3", "-fno-fast-math", "-mfma", "-frounding-math"]
    print("kernels: before=erff-paired-fma:fast_erff.c after=working-tree:fast_erff.c",
          "flags=" + " ".join(flags), flush=True)
    before = subprocess.check_output(["git", "show", "erff-paired-fma:fast_erff.c"],
                                     cwd=root, encoding="utf-8")
    after = (root / "fast_erff.c").read_text(encoding="utf-8")
    for name, source, definition, probe_result in (
        ("before", before, "float refine(float x, double initial) {", "x"),
        ("after", after, "float refine_tail(uint32_t bits) {", "(FloatBits){.bits = bits}.value"),
    ):
        if source.count(definition) != 1:
            raise ValueError(f"{name}: expected exactly one refinement definition")
        # At 2 <= |x| < 4 the actual result is within [-1,1]. Returning x
        # here makes entry to the real refinement function visible to the scan.
        probe = source.replace(definition, definition + f"\n    return {probe_result};")
        for target, code in ((name, source), (name + "-probe", probe)):
            (build / (target + ".c")).write_text(code, encoding="utf-8")
            subprocess.run([toolbin / "gcc.exe", *flags, "-shared", target + ".c",
                            "-o", target + ".dll"], cwd=build, env=env, check=True)
    # Relative source/output paths support a non-ASCII checkout under MinGW.
    source_path = os.path.relpath(script / "cold.cpp", build)
    subprocess.run([toolbin / "g++.exe", *flags, "-std=c++20", source_path,
                    "-o", "cold.exe", "-lmpfr", "-lgmp"], cwd=build, env=env, check=True)
    if not args.build_only:
        options = ["--scan-only"] if args.scan_only else []
        subprocess.run([build / "cold.exe", *options], cwd=build, env=env, check=True,
                       creationflags=subprocess.HIGH_PRIORITY_CLASS)


if __name__ == "__main__":
    main()
