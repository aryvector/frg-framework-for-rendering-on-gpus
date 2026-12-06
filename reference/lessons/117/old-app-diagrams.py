"""Lesson 117's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
OUT116 = Path(__file__).resolve().parents[1].joinpath('116', 'renders', 'make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l117-route')
    boxes = [(170, ['Steps 1 to 5', 'the work, counted'], 'purple'), (100, ['Step 6', 'the files'], 'grey'),
             (110, ['Step 7', 'the app'], 'blue'), (130, ['Step 8', 'the count'], 'green'), (90, ['Step 9', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def loop():
    """Steps 1 and 2: a ray down through three non-opaque panels, each a candidate the proceed loop hands the shader."""
    s = Svg(760, 250, 'l117-loop')
    s.text(20, 18, 'from the side: a ray straight down through the three panels, at z 0.6, 0.3 and 0', 12, INK, bold=True)
    for k, (z, x0) in enumerate([(0.6, -0.3), (0.3, 0.0), (0.0, 0.3)]):
        y = 200 - z * 220
        s.parts.append(f'<line x1="{230 + (x0 - 0.5) * 140:.0f}" y1="{y:.0f}" x2="{230 + (x0 + 0.5) * 140:.0f}" y2="{y:.0f}" stroke="#3366E6" stroke-width="4"/>')
        s.text(12, y + 4, f'z {z}', 10, SOFT)
    s.arrow(230, 40, 230, 214)
    s.text(236, 52, 'the ray, x 0', 10, SOFT)
    for k, y in enumerate([200 - 0.6 * 220, 200 - 0.3 * 220, 200]):
        s.parts.append(f'<circle cx="230" cy="{y:.0f}" r="5" fill="#C05621"/>')
    steps = [('rayQueryProceedEXT: true', 'a candidate: count 1'), ('rayQueryProceedEXT: true', 'a candidate: count 2'),
             ('rayQueryProceedEXT: true', 'a candidate: count 3'), ('rayQueryProceedEXT: false', 'nothing left: the loop ends')]
    s.text(400, 44, 'the four calls, in order (not by height)', 11, INK, bold=True)
    for k, (a, b) in enumerate(steps):
        y = 70 + k * 38
        s.text(400, y, a, 11, INK, bold=True)
        s.text(400, y + 16, b, 11, SOFT)
    s.text(20, 240, 'Not opaque, each panel is handed to the shader to accept or ignore; the order they come in is the traversal\'s.', 11, INK)
    return s.html()


def work():
    """Steps 4 and 5: the trace's candidates in one frame against the triangles each build reads."""
    s = Svg(760, 230, 'l117-work')
    total = int(next(l for l in OUT if 'candidates in all' in l).split('all: ')[1].split(',')[0])
    grid = int(next(l for l in OUT116 if 'triangles: built' in l).split()[0])
    s.text(20, 18, 'triangle work in one frame: the candidates this frame\'s rays were handed, against what each build reads', 12, INK, bold=True)
    rows = [(f'this frame\'s trace, 4,096 rays', total, 'amber', 'candidates, measured'),
            ('a build of the panel', 2, 'blue', 'triangles, at least once each'),
            ('a build of Lesson 116\'s grid', grid, 'blue', 'triangles, at least once each')]
    top = max(r[1] for r in rows)
    for k, (title, v, col, unit) in enumerate(rows):
        y = 44 + k * 44
        s.text(20, y + 14, title, 11, INK, bold=True)
        s.rect(230, y, max(2, 360 * v / top), 20, col, 2)
        s.text(600, y + 14, f'{v:,}', 11, INK, bold=True)
        s.text(600, y + 30, unit, 10, SOFT)
    s.text(20, 196, 'The trace grows with the rays and the surfaces each crosses; a build with the triangles of all it rebuilds.', 11, INK)
    s.text(20, 214, 'Rebuild Lesson 116\'s grid each frame, and its build alone reads more triangles than this whole frame\'s rays were handed.', 11, INK)
    return s.html()
