"""Lesson 116's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l116-route')
    boxes = [(150, ['Steps 1 to 5', 'the updates, measured'], 'purple'), (70, ['Step 6', 'the files'], 'grey'),
             (100, ['Step 7', 'two levels'], 'blue'), (110, ['Step 8', 'step, updates'], 'blue'), (100, ['Step 9', 'compaction'], 'blue'),
             (80, ['Step 10', 'the trace'], 'green'), (70, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def chain():
    """Steps 1 and 2: what changed, which level holds it, and the update that brings that level up to date."""
    s = Svg(760, 230, 'l116-chain')
    s.text(20, 18, 'each change lives in one level; each level is brought up to date by its own update, bottom first', 12, INK, bold=True)
    s.box(20, 44, 200, 64, ['vertex 3 dragged', 'written into the vertex buffer'], 'amber', 11, bold_first=True)
    s.box(280, 44, 200, 64, ['the BLAS refitted', 'UPDATE, into itself'], 'blue', 11, bold_first=True)
    s.box(20, 136, 200, 64, ['instance 1 moved', 'written into the instance buffer'], 'amber', 11, bold_first=True)
    s.box(280, 136, 200, 64, ['the TLAS updated', 'UPDATE, into itself'], 'green', 11, bold_first=True)
    s.box(540, 90, 200, 64, ['the trace', 'sees both changes'], 'grey', 11, bold_first=True)
    s.arrow(222, 76, 278, 76)
    s.arrow(222, 168, 278, 168)
    s.arrow(380, 110, 380, 134)
    s.arrow(482, 168, 538, 130)
    s.text(392, 126, 'its new bounds', 10, SOFT)
    s.text(20, 222, 'A buffer written is not a structure changed: neither level reads its inputs again until it is built or updated.', 11, INK)
    return s.html()


def cases():
    """Step 2: the four cases of make.out, and what each shows at the five checked pixels."""
    s = Svg(760, 250, 'l116-cases')
    s.text(20, 18, 'after the step: what the rays hit at the five checked pixels, each way the levels were kept', 12, INK, bold=True)
    starts = [('1. ', 'refit, then update'), ('2. ', 'update only'), ('3. ', 'refit only'), ('4. ', 'built anew')]
    pts = ['(25, 15)', '(52, 35)', '(44, 40)', '(25, 41)', '(17, 21)']
    for j, p in enumerate(pts):
        s.text(230 + j * 100, 48, p, 11, INK, bold=True)
    fill = {'nothing': '#000000', 'red, triangle 0': '#E64D33', 'red, triangle 1': '#8A2E1F', 'blue, triangle 0': '#3380E6',
            'blue, triangle 1': '#1F4D8A'}
    for r, (key, title) in enumerate(starts):
        k = next(i for i, l in enumerate(OUT) if l.startswith(key))
        rows = [l.strip() for l in OUT[k + 1:k + 9] if l.strip().startswith('(')]
        y = 62 + r * 38
        s.text(20, y + 16, title, 11, INK, bold=True)
        for j, line in enumerate(rows):
            what = line.split(') ', 1)[1]
            s.parts.append(f'<rect x="{230 + j * 100}" y="{y + 2}" width="22" height="20" fill="{fill[what]}"/>')
            s.text(258 + j * 100, y + 16, what.replace('triangle ', 't').replace('nothing', 'none'), 10, SOFT)
    s.text(20, 224, 'Refit only: the moved square stays where it was, and neither square is stretched. Built anew: the same as refit and update.', 11, INK)
    return s.html()


def compaction():
    """Step 4: the grid's sizes before and after compaction (make.out)."""
    s = Svg(760, 150, 'l116-compaction')
    line = next(l for l in OUT if 'built' in l and 'compacted' in l and 'triangles' in l)
    built = int(line.split('built ')[1].split(' bytes')[0])
    small = int(line.split('compacted ')[1])
    s.text(20, 18, 'a 40 x 40 grid of quads, 3,200 triangles: the bytes it was built in, and the bytes its compacted copy needs', 12, INK, bold=True)
    for k, (label, v, col) in enumerate((('built', built, 'blue'), ('compacted', small, 'green'))):
        y = 44 + k * 30
        s.text(20, y + 14, label, 11, INK, bold=True)
        s.rect(120, y, 480 * v / built, 20, col, 2)
        s.text(610, y + 14, f'{v:,}', 11, INK)
    s.text(20, 124, 'On the course\'s GPU the compacted size is the built size: nothing to reclaim. The query says, on each GPU.', 11, INK)
    return s.html()
