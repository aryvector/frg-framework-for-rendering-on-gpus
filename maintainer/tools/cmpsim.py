"""cmpsim.py LINUX_SIM WIN_SIM: per step, compare passing/total/test names between two summary.json files."""
import json, sys
a = json.load(open(sys.argv[1] + '/summary.json')); b = json.load(open(sys.argv[2] + '/summary.json'))
print('steps linux', list(a), '\nsteps win  ', list(b))
for k in a:
    if k not in b: print(k, 'missing on Windows'); continue
    x, y = a[k], b[k]
    if not isinstance(x, dict): print(k, 'same' if x == y else f'DIFF {x!r} vs {y!r}'); continue
    for f in sorted(set(x) | set(y)):
        if x.get(f) != y.get(f):
            s1, s2 = json.dumps(x.get(f))[:300], json.dumps(y.get(f))[:300]
            print(f'{k}.{f}: linux {s1}\n{" " * len(k)}  win   {s2}')
for k in b:
    if k not in a: print(k, 'only on Windows')
