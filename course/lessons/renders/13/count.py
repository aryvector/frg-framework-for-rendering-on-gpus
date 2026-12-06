"""Counts, in lavapipe's machine code for one fragment shader (fs_variant_whole), the stores of a vector register to a
fixed offset from the stack pointer, split into those before the per-pixel loop (setup, once per call) and those
inside it (between the first jmp and the backward jmp that closes the loop). For the stores inside, it finds one that
is read back later from the same offset: a spill and its reload.
Second line: the stores before the loop whose value is a constant (a broadcast from a fixed address) and the rest.
For ctl32 and ctl32nopair, a third line: the instruction that first reads each in-loop store back, by kind, and the
number of float-to-int conversions (vcvttps2dq, one in each sine's range reduction).
    python3 count.py NAME FILE.s"""
import re, sys
name, path = sys.argv[1], sys.argv[2]
lines = [l for l in open(path).read().splitlines() if re.match(r'^\s*[0-9a-f]+:\t', l)]
store = re.compile(r'\tvmov\w+\t%ymm\d+, (-?\d+)\(%rsp\)$')
jumps = [i for i, l in enumerate(lines) if re.search(r'\tjmp\t', l)]
first, back = jumps[0], max(i for i in jumps if re.search(r'\tjmp\t-\d+', lines[i]))
inside = [(i, int(m.group(1))) for i, l in enumerate(lines) if first < i < back and (m := store.search(l))]
setup = sum(1 for i, l in enumerate(lines) if i <= first and store.search(l))
example = ''
for i, off in inside:
    for j in range(i + 1, back):
        if re.search(r'\tvmov\w+\t%d\(%%rsp\), %%ymm\d+$' % off, lines[j]):
            addr = lambda k: lines[k].split(':')[0].strip()
            example = (f'\n      a spill:  {lines[i].strip()}\n      reloaded: {lines[j].strip()}'
                       f'\n      the loop: from the jmp at {addr(first)} to the jmp back at {addr(back)}')
            break
    if example: break
consts = 0
for i, l in enumerate(lines[:first + 1]):
    if (m := re.search(r'\tvmov\w+\t%(ymm\d+), -?\d+\(%rsp\)$', l)):
        src = next(lines[j] for j in range(i - 1, -1, -1) if re.search('%' + m.group(1) + '$', lines[j]))
        consts += bool(re.search(r'\tv(p)?broadcast[sd]{1,2}\t\(%r\w+\)', src))
readers = {}
for i, off in inside:
    j = next((j for j in range(i + 1, back) if re.search(r'[\t ]%d\(%%rsp\)' % off, lines[j])), None)
    k = lines[j].split('\t')[1] if j is not None else 'never'
    readers[k] = readers.get(k, 0) + 1
print(f'  {name:11s} instructions {len(lines):4d}; stack stores before the pixel loop {setup:2d}, inside it {len(inside):3d}'
      + (example if name == 'live32' else ''))
print(f'      before the loop: constants {consts}, other {setup - consts}')
if name in ('ctl32', 'ctl32nopair'):
    print('      inside, first read back by: ' + (', '.join(f'{k} {v}' for k, v in sorted(readers.items())) or 'none'))
    print(f'      float-to-int conversions: {sum(1 for l in lines if "vcvttps2dq" in l)}')
