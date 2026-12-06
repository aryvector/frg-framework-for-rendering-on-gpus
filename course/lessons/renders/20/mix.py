#!/usr/bin/env python3
"""Counts the machine instructions of one fs_variant_whole listing by mnemonic: mix.py NAME FILE"""
import sys
from collections import Counter
lines = [l.split('\t') for l in open(sys.argv[2]) if '\t' in l]
ops = Counter(p[1].split()[0] for p in lines if len(p) > 1 and p[1].strip())
masked = sum(1 for p in lines if len(p) > 2 and '{%k' in p[2])
pick = ['vmulps', 'vaddps', 'vsubps', 'vfmadd', 'vcmpltps', 'vblendvps']
print(f'{sys.argv[1]:9} {sum(ops.values())} instructions; ' + ', '.join(f'{o} {sum(v for k, v in ops.items() if k.startswith(o))}' for o in pick)
      + f'; written under a mask: {masked}')
