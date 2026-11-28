"""Reproduce the binary64 entries of both fast_erff tables with mpmath."""
from pathlib import Path
import re
import struct

import mpmath as mp

mp.mp.dps = 80
source = (Path(__file__).resolve().parents[2] / "fast_erff.c").read_text(encoding="utf-8")
slope = 2 / mp.sqrt(mp.pi)


def quotient(t):
    return mp.erf(mp.sqrt(t)) / mp.sqrt(t) if t else slope


def endpoint(index):
    return struct.unpack(">f", struct.pack(">I", index << 20))[0]


def check(name, entries):
    initializer = source.split(f" {name}[", 1)[1].split(" = {", 1)[1].split("};", 1)[0]
    literals = re.findall(r"-?0x[\da-f.]+p[+-]\d+|\b0\.0\b", initializer)
    observed = [float.fromhex(literal).hex() for literal in literals]
    expected = [float(entry).hex() for entry in entries]
    if observed != expected:
        raise ValueError(f"{name}: coefficients differ")
    print(f"{name}: {len(entries)} binary64 entries reproduced")


rows = []
for index in range(0x3f0, 0x408):
    lo, hi = endpoint(index), endpoint(index + 1)
    if index == 0x3f0:
        # erf(sqrt(t))/sqrt(t) = slope + t*remainder(t).
        def remainder(t):
            return (quotient(t) - slope) / t if t else -slope / 3

        coeff = [slope, *reversed(mp.chebyfit(remainder, [0, hi * hi], 7))]
    else:
        coeff = list(reversed(mp.chebyfit(quotient, [lo * lo, hi * hi], 8)))
    rows.extend(coeff[i] for i in (0, 2, 1, 3, 4, 6, 5, 7))
check("segment", rows)

tail = list(reversed(mp.chebyfit(lambda t: mp.erfc(t + 3), [-1, 1], 23))) + [0]
check("tail", [tail[block + parity + i]
               for block in (0, 8, 16) for parity in (0, 1) for i in (0, 2, 4, 6)])
