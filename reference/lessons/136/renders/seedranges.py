"""Every region value of seeds.out against the ranges of Apps/136a and 136b expected.spec, and how close each came to an
end of its range.
    python seedranges.py <your course folder> > seedranges.out"""
import sys
import re
import os
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'seeds.out')
def specs(app):
    out = []
    for line in open(f'{sys.argv[1]}/Apps/136{app}/expected.spec', encoding='utf-8'):
        m = re.match(r'region (\d+) (\d+) (\d+) (\d+) (mean|spread) ([\d.]+) ([\d.]+)', line)
        if m:
            out.append((','.join(m.group(1, 2, 3, 4)), m.group(5), float(m.group(6)), float(m.group(7))))
    return out
lines = open(R, encoding='utf-8').read().splitlines()
app = None
bad = runs = 0
low = {}
for line in lines:
    m = re.match(r'App (a|b): .*order: (.*)$', line)
    if m:
        app, regions = m.group(1), m.group(2).split()
        sp = specs(app)
        continue
    m = re.match(r'\s+seed (\S+)\s+(.*)$', line)
    if not m:
        continue
    runs += 1
    vals = [tuple(map(float, part.split())) for part in m.group(2).split('|')]
    for (reg, kind, lo, hi) in sp:
        mean, sd = vals[regions.index(reg)]
        v = mean if kind == 'mean' else sd
        ok = lo <= v <= hi
        bad += not ok
        d = min(v - lo, hi - v)
        key = (app, reg, kind)
        low[key] = min(low.get(key, 9), d)
        if not ok:
            print(f'outside: App {app}, seed {m.group(1)}, region {reg}, {kind} {v} not in {lo} to {hi}')
print(f'{runs} runs; values outside their check\'s range: {bad}')
for (a, reg, kind), v in low.items():
    print(f'App {a}, region {reg}, {kind}: the nearest any run came to an end of its range, {v:.4f}')
