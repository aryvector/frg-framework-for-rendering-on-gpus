"""trace_tiles.py RUN_LOG: from App A's trace lines (trace.patch), each tile the checks read: the frames that wanted
it, loaded it and evicted it; and each frame that loaded tiles, in the order loaded."""
import re, sys
want, load, gone, order = {}, {}, {}, {}
for line in open(sys.argv[1]):
    m = re.search(r'trace (\d+) wanted(.*) \| loaded(.*) \| evicted(.*?)\s+Explorer\.cpp', line)
    if not m: continue
    f = int(m.group(1))
    tiles = lambda t: [tuple(map(int, x.split(','))) for x in re.findall(r'\((\d+,\d+)\)', t)]
    for t in tiles(m.group(2)): want.setdefault(t, []).append(f)
    for t in tiles(m.group(3)): load.setdefault(t, []).append(f)
    for t in tiles(m.group(4)): gone.setdefault(t, []).append(f)
    order[f] = tiles(m.group(3))
def spans(fs):
    out, start = [], None
    for i, f in enumerate(fs):
        if start is None: start = f
        if i + 1 == len(fs) or fs[i + 1] != f + 1:
            out.append(f'{start}' if start == f else f'{start}-{f}'); start = None
    return ', '.join(out) or 'never'
for t in [(1, 1), (1, 7), (2, 10), (12, 5), (9, 6), (9, 8), (10, 9), (7, 8)]:
    print(f'tile {t}: wanted {spans(want.get(t, []))}; loaded {spans(load.get(t, []))}; evicted {spans(gone.get(t, []))}')
for f in (74, 77, 87):
    print(f'frame {f} loaded, in order: {order.get(f)}')
