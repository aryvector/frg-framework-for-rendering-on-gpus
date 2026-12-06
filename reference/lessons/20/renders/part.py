#!/usr/bin/env python3
"""The shader's own part of one fs_variant_whole listing: the instructions after uv is made (the last vdivps), up to
the first store of a value they worked out. The driver's own lines among them are left out: stores of values the part
did not work out (the alpha, 1.0), and the count of covered pixels (vmovmskps, popcnt, add). part.py NAME FILE [--list]"""
import re, sys
ins = [l.rstrip('\n').split('\t', 1)[1] for l in open(sys.argv[2]) if '\t' in l]
start = max(i for i, t in enumerate(ins) if t.startswith('vdivps')) + 1
part, written = [], set()
for t in ins[start:]:
    op, _, args = t.partition('\t')
    regs = re.findall(r'%(\w+)', re.sub(r'\{[^}]*\}', '', args))    # {%k1} {z} name the mask, not the destination
    if '(' in args:                                                  # a store to memory
        # shortcut: a memory source (vmulps (%rsp), ...) is taken for a store too; right for this lesson's four listings, check by hand for another shader
        if regs and regs[0] in written: break                        # the first colour stored ends the part
        continue
    if not op.startswith('v') or op == 'vmovmskps': continue
    part.append(t); written.add(regs[-1])                            # AT&T: the destination is the last operand
print(f'{sys.argv[1]:9} its own part, after uv and before the stores: {len(part)} instructions')
if '--list' in sys.argv:
    for t in part:
        print('    ' + t.replace('\t', ' '))
