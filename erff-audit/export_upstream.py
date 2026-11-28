"""Emit the standalone CORE-MATH erff.c to the specified output file."""
from pathlib import Path
import sys


if len(sys.argv) != 2:
    sys.exit("usage: python erff-audit/export_upstream.py OUTPUT.c")

source = (Path(__file__).resolve().parents[1] / "fast_erff.c").read_bytes()
signature = b"float fast_erff(float x)"
if source.count(signature) != 1:
    sys.exit("could not identify the public fast_erff definition")
Path(sys.argv[1]).write_bytes(source.replace(signature, b"float cr_erff(float x)"))
