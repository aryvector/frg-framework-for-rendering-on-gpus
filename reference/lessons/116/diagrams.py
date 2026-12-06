"""Lesson 116's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l116-route')
    boxes = [(132, ['Steps 1 to 6', 'measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (218, ['Steps 8 to 13', 'App A: swaying grass'], 'blue'), (218, ['Steps 14 to 19', 'App B: asteroids'], 'green'),
             (66, ['Step 20', 'run'], 'grey')]
    x = 6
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
    s.text(20, 18, 'after the step: what the rays hit at five pixels, each way the levels were kept', 12, INK, bold=True)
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


def apps():
    """Step 5: the two apps' structures, and what each does with them after its first build."""
    s = Svg(760, 310, 'l116-apps')
    s.text(20, 18, 'App A: two bottom levels, one refitted every frame; a top level of two records, updated every frame', 12, INK, bold=True)
    s.box(20, 32, 200, 50, ['the meadow', '7,168 triangles, updatable'], 'blue', 11, bold_first=True)
    s.box(20, 92, 200, 50, ['the leaf', '2 triangles, built once'], 'amber', 11, bold_first=True)
    s.box(260, 32, 150, 50, ['record 0', 'the meadow, index 0'], 'blue', 11, bold_first=True)
    s.box(260, 92, 150, 50, ['record 1', 'the leaf, index 1'], 'amber', 11, bold_first=True)
    s.line(220, 57, 260, 57, dashed=True)
    s.line(220, 117, 260, 117, dashed=True)
    s.box(470, 46, 270, 82, ['each frame, in this order', '1. the meadow refitted (new points)', '2. the top level updated (its new', '    bounds, the leaf\'s new record)'], 'green', 11, bold_first=True)
    s.arrow(412, 87, 468, 87)
    s.text(20, 178, 'App B: three bottom levels built to be compacted; copies of their compacted size; the originals freed', 12, INK, bold=True)
    for k, (name, tris) in enumerate((('rock 0', '80'), ('rock 1', '360'), ('rock 2', '1,520'))):
        y = 194 + k * 34
        s.box(20, y, 170, 28, [f'{name}: {tris} triangles'], 'grey', 11, dashed=True)
        s.box(260, y, 150, 28, [f'{name}, compacted'], 'green', 11)
        s.arrow(192, y + 14, 258, y + 14)
    s.text(196, 188, 'query, copy', 10, SOFT)
    s.box(470, 200, 270, 82, ['the top level: 151 records', 'the moon (rock 2, index 3), then', '150 rocks of kind i % 3, each', 'naming a compacted copy'], 'blue', 11, bold_first=True)
    s.arrow(412, 241, 468, 241)
    s.text(20, 302, 'dashed: freed once the copies exist', 10, SOFT)
    return s.html()


def bounds():
    """Step 13: why the top level is updated after the refit, even where no record changed: it holds a box for each
    bottom level, worked out when the top level was last built or updated."""
    s = Svg(760, 230, 'l116-bounds')
    s.text(20, 18, 'the top level keeps a box round each bottom level, as the bottom level was at the top level\'s last build or update', 12, INK, bold=True)
    for k, (title, lean, box_lean, note) in enumerate((('built, first frame', 10, 10, 'the box fits the blades'),
                                                       ('refitted, top level not updated', 44, 10, 'tips outside the old box: missed'),
                                                       ('refitted, then updated', 44, 44, 'the box fits again'))):
        x0 = 20 + k * 250
        s.text(x0, 46, title, 11, INK, bold=True)
        for b in range(4):
            bx = x0 + 30 + b * 36
            s.path(f'M{bx},190 Q{bx},150 {bx + lean},110', arrow=False)
        s.rect(x0 + 20, 104, 120 + box_lean, 90, 'green', 2, dashed=True)
        s.text(x0, 216, note, 10, SOFT)
    return s.html()


def frame():
    """Step 13: App A's frame, in the order it runs."""
    return flow('l116-frame', [
        ('start', ['ExecuteIteration(frame): t = frame.Index() / 24', 'the GPU is idle: the last fence was waited']),
        ('do', ['the CPU: the blades shaped for t, copied', 'into the vertex buffer; the leaf\'s record', 'for t, copied into the instance buffer'], 'amber'),
        ('do', ['record: the meadow refitted, an update', 'in place, with its own scratch']),
        ('do', ['a barrier: the refit\'s writes before', 'the next build\'s reads'], 'amber'),
        ('do', ['record: the top level updated, in place,', 'over the two records']),
        ('do', ['a barrier: the update\'s writes before', 'the compute shader\'s reads'], 'amber'),
        ('end', ['the trace: descriptors pushed, push', 'constants, the dispatch; the blit; Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def compact():
    """Steps 18 and 19: App B's compaction, in order."""
    return flow('l116-compact', [
        ('start', ['three rocks built with ALLOW_COMPACTION', 'each a structure of its built size']),
        ('do', ['one submit: the 3 queries reset; the 3', 'compacted sizes written into them']),
        ('do', ['read: 64-bit values, each with its', 'availability; a stride of 16 bytes'], 'amber'),
        ('do', ['for each rock: a buffer and a structure', 'of exactly its compacted size']),
        ('do', ['one submit: 3 copies, mode COMPACT;', 'a barrier after them'], 'amber'),
        ('end', ['the originals destroyed, their buffers', 'freed; the top level names the copies']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def results():
    """Step 18: what vkGetQueryPoolResults writes for three queries, 64-bit values with their availability."""
    s = Svg(760, 150, 'l116-results')
    s.text(20, 18, 'three queries, 64-bit values with their availability, a stride of 16 bytes: six 64-bit words', 12, INK, bold=True)
    for k in range(6):
        x = 20 + k * 120
        q = k // 2
        s.box(x, 40, 112, 44, [f'query {q}', 'size' if k % 2 == 0 else 'available'], 'blue' if k % 2 == 0 else 'green', 11, bold_first=True)
        s.text(x + 4, 102, f'byte {8 * k}', 10, SOFT)
    s.text(20, 132, 'Each query: its value, then its availability, "directly after". The stride is the step from one query to the next.', 11, INK)
    return s.html()


def corners():
    """Step 15: how the shader finds the struck triangle's three corners, by address."""
    s = Svg(760, 200, 'l116-corners')
    s.text(20, 18, 'from the hit to the triangle\'s corners: two blocks reached by address, both in the push constants', 12, INK, bold=True)
    s.box(20, 40, 170, 60, ['the committed hit', 'custom index m', 'primitive index p'], 'grey', 11, bold_first=True)
    s.box(250, 40, 220, 60, ['indices[rock]', 'i[3p], i[3p + 1], i[3p + 2]', 'one uint each'], 'amber', 11, bold_first=True)
    s.box(530, 40, 210, 60, ['points[rock]', 'p[a], p[b], p[c]', 'scalar: 12 bytes each'], 'blue', 11, bold_first=True)
    s.arrow(192, 70, 248, 70)
    s.arrow(472, 70, 528, 70)
    s.text(196, 62, 'rock', 10, SOFT)
    s.box(250, 130, 490, 44, ['normal = cross(b - a, c - a), through the object-to-world matrix, facing the eye'], 'green', 11)
    s.arrow(635, 102, 635, 128)
    s.text(20, 150, 'rock = min(m, 2):', 11, INK)
    s.text(20, 166, 'the moon is rock 2', 11, INK)
    return s.html()


def bars():
    """Step 15: where the bars are, in pixels, from the picture's bottom edge."""
    s = Svg(760, 230, 'l116-bars')
    s.text(20, 18, 'the panel over the bottom left: four pairs, 40 pixels apart; a share of 1 is 100 pixels', 12, INK, bold=True)
    base = 190
    s.rect(20, base - 130, 330, 150, 'grey', 2)
    for p in range(4):
        x = 44 + p * 76
        s.rect(x, base - 100, 22, 100, 'grey', 1)
        s.rect(x + 26, base - 100, 22, 100, 'amber', 1)
        s.text(x, base + 14, 'rock ' + str(p) if p < 3 else 'all', 10, INK)
    s.line(20, base, 350, base, dashed=True)
    s.text(370, base + 4, 'base: 24 pixels above the bottom edge', 11, INK)
    s.text(370, base - 96, 'grey: built, always 100 pixels', 11, INK)
    s.text(370, base - 80, 'orange: compacted, 100 x the share,', 11, INK)
    s.text(370, base - 64, 'drawn up to 115', 11, INK)
    s.text(370, base - 30, 'checked: the foot of the fourth orange bar,', 11, INK)
    s.text(370, base - 14, 'and 108 above the base in rock 1\'s orange column', 11, INK)
    return s.html()
