#!/usr/bin/env python3
"""In one fs_variant_whole listing: each test of a mask register (kortest) that a jump follows, with the comparison
that made the mask, and where the jump lands. jumps.py FILE"""
import re, sys
ins = []
for l in open(sys.argv[1]):
    m = re.match(r'\s*([0-9a-f]+):\t(\S+)\t?(.*)', l.rstrip('\n'))
    if m: ins.append((int(m.group(1), 16), m.group(2), m.group(3)))
at = {o: i for i, (o, _, _) in enumerate(ins)}
for i in range(len(ins) - 2):
    o, op, args = ins[i]
    if not op.startswith('kortest') or not ins[i + 1][1].startswith('j'): continue
    made = next(ins[k] for k in range(i - 1, -1, -1) if ins[k][1].startswith('vcmp') and args.split(',')[0] in ins[k][2])
    jo, jop, jarg = ins[i + 1]
    target = ins[i + 2][0] + int(jarg)
    where = 'forward' if target > jo else 'backward'
    landed = ins[at[target]] if target in at else None
    print(f'{made[1]} {made[2]}   then   {op} {args}   then   {jop} {jarg}: {where}, from {jo:x} to {target:x}'
          + (f' ({landed[1]} {landed[2]})' if landed else ''))
