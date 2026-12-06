"""Lesson 112's figures."""
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
_D = Path(__file__).with_name('renders').joinpath('frame.bin').read_bytes()
N, L = struct.unpack('<2I', _D[:8])
FLAGS = list(struct.unpack(f'<{N}I', _D[16:16 + 4 * N]))
LIST = list(struct.unpack(f'<{L}I', _D[16 + 4 * N:16 + 4 * N + 4 * L]))
REF = [o for o in range(N) if FLAGS[o]]                       # the reference's list: the visible objects in index order
LETTER = {'G': ('#00CC00', 'fine'), 'R': ('#E60000', 'missing'), 'Y': ('#E6CC00', 'drawn though culled'),
          'M': ('#CC00CC', 'drawn twice or more')}


def row(prefix):
    k = next(i for i, l in enumerate(OUT) if l.startswith(prefix))
    return OUT[k + 1].split()[-1]


def route():
    s = Svg(760, 92, 'l112-route')
    boxes = [(150, ['Steps 1 to 5', 'the check, measured'], 'purple'), (90, ['Step 6', 'the files'], 'grey'),
             (190, ['Steps 7 to 11', 'App A, the harbour'], 'blue'), (190, ['Steps 12 to 16', 'App B, the telescope'], 'green'),
             (80, ['Step 17', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def counts():
    """Steps 1 and 2: the reference's flags, the GPU's list, and each object's count against its flag (frame.bin)."""
    s = Svg(760, 300, 'l112-counts')
    c = 22
    x0 = 20 + (760 - 40 - 32 * c) // 2
    s.text(20, 18, "frame.bin: the reference's flag for each object, the GPU's list, and what the check makes of them", 12, INK,
           bold=True)
    s.text(20, 44, 'the reference: 1 visible, 0 culled; one column an object', 11, INK, bold=True)
    for o in range(N):
        x = x0 + o * c
        s.text(x + (c - 1) / 2, 62, str(o), 8, SOFT, 'middle')
        s.parts.append(f'<rect x="{x}" y="66" width="{c - 1}" height="18" fill="{"#BEE3F8" if FLAGS[o] else "#EDF2F7"}"/>')
        s.text(x + (c - 1) / 2, 79, str(FLAGS[o]), 10, INK, 'middle')
    s.text(20, 112, f"the GPU's list: {L} ids in its own order; object 0 in yellow, object 3 twice in magenta, 6 nowhere", 11, INK, bold=True)
    w = 30
    lx = 20 + (760 - 40 - L * w) // 2
    for i, o in enumerate(LIST):
        x = lx + i * w
        mark = {0: '#E6CC00', 3: '#CC00CC'}.get(o)
        s.parts.append(f'<rect x="{x}" y="120" width="{w - 2}" height="20" fill="{mark or "#EDF2F7"}"/>')
        s.text(x + (w - 2) / 2, 134, str(o), 10, '#FFFFFF' if mark else INK, 'middle')
    s.text(20, 164, 'the count of each id in the list, against the flag; the report', 11, INK, bold=True)
    cpu = row('worked out on the CPU:')
    for o in range(N):
        x = x0 + o * c
        n = LIST.count(o)
        s.text(x + (c - 1) / 2, 182, str(n), 10, INK, 'middle')
        s.parts.append(f'<rect x="{x}" y="188" width="{c - 1}" height="18" fill="{LETTER[cpu[o]][0]}"/>')
    for k, (ch, (colour, name)) in enumerate(LETTER.items()):
        s.parts.append(f'<rect x="{20 + k * 180}" y="222" width="14" height="14" fill="{colour}"/>')
        s.text(40 + k * 180, 234, name, 11, INK)
    s.text(20, 262, 'Object 6: flag 1, count 0, missing. Object 0: flag 0, count 1, drawn though culled. Object 3: count 2,', 11, INK)
    s.text(20, 280, 'drawn twice. Every other object\'s count equals its flag: 29 green, wherever in the list each one is.', 11, INK)
    assert [LIST.count(o) for o in (6, 0, 3)] == [0, 1, 2] and (FLAGS[6], FLAGS[0], FLAGS[3]) == (1, 0, 1)
    assert cpu.count('G') == 29
    return s.html()


def positions():
    """Step 3: the reference's list and the GPU's, slot by slot; the same objects, mostly in other places."""
    s = Svg(760, 190, 'l112-positions')
    w = 30
    lx = 20 + (760 - 40 - L * w) // 2
    s.text(20, 18, "slot by slot: the reference's list, the visible objects in index order, and the GPU's", 12, INK, bold=True)
    for r, (title, ids) in enumerate([("the reference's list", REF), ("the GPU's list", LIST)]):
        y = 44 + r * 50
        s.text(20, y, title, 11, INK, bold=True)
        for i, o in enumerate(ids):
            same = i < len(REF) and i < len(LIST) and REF[i] == LIST[i]
            s.parts.append(f'<rect x="{lx + i * w}" y="{y + 6}" width="{w - 2}" height="20" fill="{"#C6F6D5" if same else "#FED7D7"}"/>')
            s.text(lx + i * w + (w - 2) / 2, y + 20, str(o), 10, INK, 'middle')
    same = sum(REF[i] == LIST[i] for i in range(min(len(REF), len(LIST))))
    assert same == 0
    s.text(20, 148, f'Green would be the same object in the same slot: none of {len(REF)}. Compared slot by slot, every visible', 11, INK)
    s.text(20, 166, 'object looks missing: measured, 22 of 32 flagged, 20 of them drawn exactly once, as they should be.', 11, INK)
    return s.html()


def report():
    """Steps 2 and 3: the 32 x 1 report as the check writes it, the list reversed, and with each mistake (make.out)."""
    cases = [('1. ', 'as written'), ('2. ', 'read from the end'), ('3. ', 'by position'), ('4. ', 'drawn or not'),
             ('5. ', 'only missing')]
    s = Svg(760, 70 + 30 * len(cases) + 50, 'l112-report')
    s.text(20, 18, 'the 32 x 1 report: one pixel an object; outlined, a pixel unlike the check worked out on the CPU', 12, INK,
           bold=True)
    cpu = row('worked out on the CPU:')
    c = 17
    for k, (key, title) in enumerate(cases):
        r = row(key)
        y = 40 + k * 30
        s.text(20, y + 13, title, 11, INK, bold=True)
        for o, ch in enumerate(r):
            bad = ch != cpu[o]
            s.parts.append(f'<rect x="{120 + o * c}" y="{y}" width="{c - 1}" height="{c - 1}" fill="{LETTER[ch][0]}" '
                           f'stroke="{"#1A202C" if bad else "#FFFFFF"}" stroke-width="{2 if bad else 0.5}"/>')
        s.text(120 + 32 * c + 8, y + 13, f'{sum(a != b for a, b in zip(r, cpu))} unlike', 10, SOFT)
    y = 40 + len(cases) * 30 + 6
    for k, (ch, (colour, name)) in enumerate(LETTER.items()):
        s.parts.append(f'<rect x="{20 + k * 180}" y="{y}" width="14" height="14" fill="{colour}"/>')
        s.text(40 + k * 180, y + 12, name, 11, INK)
    s.text(20, y + 40, 'Read from the end, the report is the same: counts do not depend on order. Each mistake hides a fault or invents one.', 11, INK)
    return s.html()


def band():
    """Steps 4 and 11: one plane's margin, the band where float rounding may decide, and what each verdict needs."""
    s = Svg(760, 230, 'l112-band')
    s.text(20, 18, "one plane: the margin (the plane's sum at the centre, plus the radius), worked out in double", 12, INK, bold=True)
    y, x0, x1, mid = 96, 60, 700, 380
    s.parts.append(f'<rect x="{x0}" y="{y - 16}" width="{mid - 60 - x0}" height="32" fill="#E2E8F0"/>')
    s.parts.append(f'<rect x="{mid - 60}" y="{y - 16}" width="120" height="32" fill="#FBD38D"/>')
    s.parts.append(f'<rect x="{mid + 60}" y="{y - 16}" width="{x1 - mid - 60}" height="32" fill="#C6F6D5"/>')
    s.text((x0 + mid - 60) / 2, y + 5, 'Cull: below minus the bound', 11, INK, 'middle')
    s.text(mid, y + 5, 'Either', 11, INK, 'middle')
    s.text((mid + 60 + x1) / 2, y + 5, 'Keep (if so on every plane)', 11, INK, 'middle')
    s.line(mid, y - 26, mid, y + 26, col=INK)
    s.text(mid, y - 32, '0', 11, INK, 'middle')
    s.text(mid - 60, y + 34, '-bound', 10, SOFT, 'middle')
    s.text(mid + 60, y + 34, '+bound', 10, SOFT, 'middle')
    s.text(20, 150, 'bound = 10 u (|q.x c.x| + |q.y c.y| + |q.z c.z| + |q.w| + |r|), u = 2^-24: three products and four sums, each', 11, INK)
    s.text(20, 168, 'rounded up or down, in any order. For boat 6 about 0.000025: the band is drawn far wider than it is.', 11, INK)
    s.text(20, 196, 'Boat 0 sits on 0: either answer is right. Boat 6 has a margin of 0.043: Keep, so leaving it out is a fault,', 11, INK)
    s.text(20, 214, 'unless the check allows a guessed 0.05, which calls it Either and lets the fault through.', 11, INK)
    return s.html()


def audit():
    """Steps 4 and 15: what the query counts, what the CPU expects, and where they are compared."""
    s = Svg(760, 200, 'l112-audit')
    s.text(20, 18, 'the audit: the GPU writes the commands, a query counts what they did, the CPU says what they should do', 12, INK, bold=True)
    s.box(20, 40, 150, 50, ['generator', 'count, prefix sum, place'], 'blue', 11, bold_first=True)
    s.box(200, 40, 150, 50, ['vkCmdDrawIndirect', 'inside query 0'], 'blue', 11, bold_first=True)
    s.box(380, 40, 190, 50, ['the statistics', 'vertices, triangles, VS runs'], 'purple', 11, bold_first=True)
    s.box(380, 120, 190, 50, ['the expected', 'GenerateInstancedDraws'], 'green', 11, bold_first=True)
    s.box(600, 80, 150, 50, ['the lamps', 'equal, equal, at least'], 'grey', 11, bold_first=True)
    s.arrow(171, 65, 199, 65)
    s.arrow(351, 65, 379, 65)
    s.arrow(571, 70, 599, 95)
    s.arrow(571, 140, 599, 115)
    s.text(20, 120, 'GPU, this frame', 10, SOFT)
    s.text(20, 150, 'CPU: the stars it keeps,', 10, SOFT)
    s.text(20, 166, 'by the same test, once', 10, SOFT)
    s.text(380, 190, 'read back a frame later, with Read()', 10, SOFT)
    return s.html()
