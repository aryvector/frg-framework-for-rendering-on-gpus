#!/usr/bin/env python3
"""Reads the measuring program's report and prints 'k of 2 passing': check 1 — direct light converged against exact values, means
within 0.2% (its noise is about 0.034%); check 2 — converged references with and without Russian roulette, means within 0.03% (their
image means differ by about 0.003% by noise alone: a 0.2% tolerance let a -0.13% roulette bias through)."""
import re, sys
text = open(sys.argv[1]).read()
c1 = re.search(r'check 1.*\(([+-]\d+\.\d+)%\)', text); c2 = re.search(r'check 2.*\(([+-]\d+\.\d+)%\)', text)
ok = [bool(c1) and abs(float(c1.group(1))) <= 0.2, bool(c2) and abs(float(c2.group(1))) <= 0.03]
for name, good, m in (("direct light against exact", ok[0], c1), ("roulette against none", ok[1], c2)):
    if not good: print(f"  FAILED: {name}: {m.group(1) + '%' if m else 'no line in the report'}")
print(f"  {sum(ok)} of 2 passing")
