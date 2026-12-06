"""Lesson 111's figures."""
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
_D = Path(__file__).with_name('renders').joinpath('objects.bin').read_bytes()
N = struct.unpack('I', _D[:4])[0]
OBJ = [struct.unpack('4I', _D[16 + 16 * k:32 + 16 * k]) for k in range(N)]
BASE = [(1.0, 0.3, 0.3), (0.3, 1.0, 0.3), (0.3, 0.3, 1.0)]
MI = {0: 0, 1: 1, 16: 2, 17: 3}


def colour(o):
    v, m, mesh, _ = OBJ[o]
    sh = 0.4 + 0.2 * MI[mesh]
    return '#%02x%02x%02x' % tuple(round(c * sh * 255) for c in BASE[m])


def slots(case):
    k = next(i for i, l in enumerate(OUT) if l.startswith(f'{case}. '))
    return OUT[k + 1].split(':')[1].split() + OUT[k + 2].split(':')[1].split()


def route():
    s = Svg(760, 92, 'l111-route')
    boxes = [(198, ['Steps 1 to 5', 'the sort, and the apps measured'], 'purple'), (80, ['Step 6', 'the files'], 'grey'),
             (168, ['Steps 7 to 10', 'App A: embers, far to near'], 'blue'),
             (168, ['Steps 11 to 14', 'App B: toys, in batches'], 'green'), (80, ['Step 15', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def key():
    """Steps 1 and 3: the key's bits, material high, mesh low; meshes 16 and 17 in 4 bits spill into the material."""
    s = Svg(760, 218, 'l111-key')
    s.text(20, 18, 'material 0, mesh 17: the key, material in the high bits and the mesh in the low', 12, INK, bold=True)
    for row, (shift, title) in enumerate([(8, 'the mesh in the low 8 bits: key 17'), (4, 'the mesh in the low 4 bits: key 17, read as material 1, mesh 1')]):
        y = 44 + row * 70
        s.text(20, y + 14, title, 11, INK, bold=True)
        key = (0 << shift) | 17
        bits = 12
        for b in range(bits):
            bit = (key >> (bits - 1 - b)) & 1
            in_mesh = (bits - 1 - b) < shift
            col = 'amber' if in_mesh else 'blue'
            s.box(380 + b * 30, y, 26, 26, [str(bit)], col, 11)
        s.text(380 + (bits - shift) * 30 - 2, y + 40, f'mesh: {shift} bits', 10, SOFT, 'start')
    s.text(20, 186, 'Blue: the material\'s bits; amber: the mesh\'s. Mesh 17 is 10001 and mesh 16 is 10000: five bits each, so four', 11, INK)
    s.text(20, 204, 'leave the top bit in the material: material 0\'s meshes 16 and 17 read as material 1\'s meshes 0 and 1.', 11, INK)
    return s.html()


def order():
    """Steps 2 and 3: the 32 slots as the sort left them (make.out), each coloured by its object's key."""
    cases = [('1', 'as the lesson writes it'), ('2', 'the mesh in 4 bits'), ('3', 'no tie-break'), ('4', 'culled counted'),
             ('5', 'mesh first')]
    s = Svg(760, 70 + 44 * len(cases) + 20, 'l111-order')
    s.text(20, 18, 'the 32 slots after the sort: each object at its rank, in its key\'s colour, its id below; black: no object', 12, INK, bold=True)
    w = 19
    for r, (case, title) in enumerate(cases):
        y = 40 + r * 44
        s.text(20, y + 14, title, 11, INK, bold=True)
        for k, v in enumerate(slots(case)):
            fill = '#000000' if v == '-' else colour(int(v))
            s.parts.append(f'<rect x="{150 + k * w}" y="{y}" width="{w - 1}" height="20" fill="{fill}"/>')
            if v != '-':
                s.text(150 + k * w + (w - 1) / 2, y + 32, v, 8, SOFT, 'middle')
    s.text(20, 40 + 44 * len(cases) + 8, 'Each run of one colour is one indirect draw: 12 runs as the lesson writes it, every visible object in one.', 11, INK)
    return s.html()


def embers():
    """Step 4 and Step 9: App A's frame, the sort's work in one group, then the draws in the sorted order."""
    return flow('l111-embers', [
        ('start', ['sort.comp: one group of 256, one invocation an ember', 'pushed: row 2 of the view matrix, the frame']),
        ('do', ['move: angle + spin x frame; now[place] = where it is', 'key: 65535 at depth 4 or nearer, 0 at 14 or further']),
        ('do', ['16 passes, bit 0 first: a stable split by one bit', 'ballot, exclusive bit count, a barrier, the move, a barrier']),
        ('do', ['sorted[place] = (key, ember): far first', 'a barrier: compute writes, vertex shader reads']),
        ('do', ['the pillar, opaque: depth tested and written'], 'grey'),
        ('do', ['256 embers, instance k = sorted[k].y, far to near:', 'premultiplied over, depth tested, not written']),
        ('end', ['the strip: slot k at x = 2k, grey by its key', 'sorted, it brightens from left to right']),
    ], main_w=520, side_w=200).html()


def batches():
    """Step 4 and Step 12: App B's sorted list at the reference run (renders/appvariants.out), its runs, the twelve
    commands, and the three batches."""
    line = next(l for l in (Path(__file__).with_name('renders') / 'appvariants.out').read_text().splitlines()
                if "the commands' counts:" in l)
    groups = line.split("the commands' counts: ")[1].split(', ')
    counts = [[int(v) for v in g.split()[1:]] for g in groups]
    names = [g.split()[0] for g in groups]
    shapes = ['balls', 'crates', 'gems', 'spikes']
    cols = ['red', 'blue', 'amber']
    total = sum(sum(c) for c in counts)
    s = Svg(760, 250, 'l111-batches')
    s.text(20, 18, f'the sorted list: {total} kept toys, by material, then shape, then number; a run for each pair', 12, INK, bold=True)
    x, scale = 20.0, 720.0 / total
    for m, row in enumerate(counts):
        for sh, n in enumerate(row):
            w = n * scale
            s.box(x, 32, w - 2, 40, [str(n)], cols[m], 10)
            x += w
    s.text(20, 96, 'the 12 commands: command m x 4 + s, firstInstance where its run starts, instanceCount its length', 12, INK, bold=True)
    for c in range(12):
        m, sh = divmod(c, 4)
        before = sum(sum(r) for r in counts[:m]) + sum(counts[m][:sh])
        s.box(20 + c * 60, 108, 56, 56, [f'{c}', shapes[sh], f'from {before}', f'x {counts[m][sh]}'], cols[m], 9, bold_first=True)
    for m in range(3):
        x0 = 20 + m * 240
        s.box(x0, 186, 232, 44, [f'bind {names[m]}\'s pipeline', f'one multi-draw of 4, from byte {m * 80}'], cols[m], 10, bold_first=True)
    return s.html()
