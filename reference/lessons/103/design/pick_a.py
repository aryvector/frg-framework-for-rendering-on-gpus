"""Candidate check cells for App A: cells whose count every rule allowed agrees on (each triangle robustly in or out)."""
from geo import shader_overlaps, centre_in, classify, distance
from wires_a import wires, strip_tris, counts
from compare_a import colour

M = 0.1
W = wires(); T = [strip_tris(p) for p in W]
TL = [strip_tris(p, 'list') for p in W]
emu = counts(T, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1)))
normal = counts(T, lambda t, x, y: centre_in(t, x, y))
nosign = counts(T, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1), use_sign=False))
boxonly = counts(T, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1), use_sign=True) or
                 (max(p[0] for p in t) > x and min(p[0] for p in t) < x + 1 and max(p[1] for p in t) > y and min(p[1] for p in t) < y + 1))
listrule = counts(TL, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1)))

def robust(x, y):
    """[n per wire] when every triangle is robustly in or out of cell (x, y), else None; and the least distance of
    the triangles that are out."""
    n = [0, 0, 0]; least = 99
    for w, tris in enumerate(T):
        for t in tris:
            c = classify(t, x, y, M)
            if c == '?': return None, 0
            if c == 'in': n[w] += 1
            else: least = min(least, distance(t, (x, y), (x + 1, y + 1)))
    return n, least

print('no sign: wires lit', [sum(1 for v in nosign.values() if v[w]) for w in range(3)], 'of',
      [sum(1 for v in emu.values() if v[w]) for w in range(3)])
rows = []
for y in range(64):
    for x in range(64):
        e = emu.get((x, y), [0, 0, 0])
        n, least = robust(x, y)
        if n is None: continue
        assert n == e, (x, y, n, e)
        tags = []
        if sum(e) and not sum(normal.get((x, y), [0, 0, 0])): tags.append('normal-misses')
        if not sum(e) and sum(boxonly.get((x, y), [0, 0, 0])) and least > 0.6: tags.append('box-only-lights(%.2f)' % least)
        if sum(1 for v in e if v) >= 2: tags.append('crossing')
        if e != nosign.get((x, y), [0, 0, 0]): tags.append('nosign-differs')
        if e != listrule.get((x, y), [0, 0, 0]): tags.append('list-differs')
        if tags: rows.append(((x, y), e, colour(e), tags))
for r in rows:
    print(r)
