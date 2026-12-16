"""Lesson 98's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l98-route')
    boxes = [(170, ['Steps 1 to 5', 'the problem'], 'purple'), (90, ['Step 6', 'the file'], 'grey'),
             (120, ['Step 7', 'live passes'], 'blue'), (110, ['Step 8', 'the plan'], 'blue'), (120, ['Step 9', 'its check'], 'green'),
             (90, ['Step 10', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def frame_intro():
    """Step 1: the same frame, before anything is measured: no result of Step 3 in it."""
    return frame(intro=True)


def frame(intro=False):
    """Step 8 (and, without its measured lines, Step 1): the five passes, the culled one, and each resource's life over
    the four that run."""
    assert 'gradient 0, mask 1, debug view none, scene 2, legend 3' in OUT[4]
    assert 'scene 2, legend 2' in OUT[12] and 'like the legend\'s: 16384 of 16384' in OUT[15]
    s = Svg(760, 266, 'l98-frame-intro' if intro else 'l98-frame')
    s.text(20, 18, 'the frame: four passes run, in order; a bar for each resource\'s life, the outputs to the end', 12, INK, bold=True)
    x0, pw = 210, 130
    for k, name in enumerate(['gradient', 'mask', 'combine', 'legend']):
        s.box(x0 + k * pw + 4, 32, pw - 8, 30, [f'{k}: {name}'], 'grey', 11, bold_first=True)
    rows = [('gradient, slot 0', 0, 3, 'blue', ''), ('mask, slot 1', 1, 3, 'blue', ''),
            ('scene, slot 2', 2, 3, 'green', 'an output: to the end'), ('legend, slot 3', 3, 3, 'green', 'an output')]
    for r, (name, a, b, col, note) in enumerate(rows):
        y = 78 + r * 38
        s.text(20, y + 20, name, 11, INK, bold=True)
        s.box(x0 + a * pw + 4, y + 2, (b - a + 1) * pw - 8, 28, [note] if note else [''], col, 11)
    s.text(20, 250, 'the debug pass writes the debug view, which nothing reads and no one keeps: culled, and the view has no memory', 11, INK)
    return s.html()


def walk(name='l98-walk'):
    """Step 4: the walk back over light, blur (in place) and tonemap, the set of needed resources after each pass, in both
    orders (fixit 98a's frame; Test98's "An in-place pass keeps its producer alive" is the same case;
    renders/traces.cpp byhand_step4_table runs it)."""
    s = Svg(760, 250, name)
    s.text(20, 18, 'the walk back from the output, the picture; blur reads and writes the lit image in place', 12, INK, bold=True)
    passes = [('tonemap', 'reads lit, writes picture'), ('blur', 'reads lit, writes lit'), ('light', 'writes lit')]
    right = [('{picture}', '{lit}', 'live'), ('{lit}', '{lit}', 'live'), ('{lit}', '{ }', 'live')]
    wrong = [('{picture}', '{lit}', 'live'), ('{lit}', '{ }', 'live'), ('{ }', '{ }', 'culled')]
    s.text(220, 44, 'writes out, then reads in (right)', 11, INK, bold=True)
    s.text(490, 44, 'reads in, then writes out (wrong)', 11, '#742A2A', bold=True)
    for k, (name, uses) in enumerate(passes):
        y = 58 + k * 62
        s.box(20, y, 180, 46, [name, uses], 'grey', 11, bold_first=True)
        for x0, rows, col in ((220, right, 'green'), (490, wrong, 'amber')):
            before, after, verdict = rows[k]
            s.box(x0, y, 250, 46, [f'the set on arrival {before}: {verdict}', f'the set after it: {after}'],
                  col if verdict == 'live' else 'grey', 11, bold_first=True, dashed=verdict != 'live')
        if k + 1 < len(passes):
            s.arrow(110, y + 48, 110, y + 60)
    return s.html()

