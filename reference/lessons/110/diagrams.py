"""Lesson 110's figures."""
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def counts(case):
    """make.out's counts for case n: commands, pipeline binds, set binds, bytes, draws, dispatches, indirect draws."""
    k = next(i for i, l in enumerate(OUT) if l.startswith(f'{case}. '))
    a = re.search(r'(\d+) commands: (\d+) pipeline binds, (\d+) set binds, (\d+) bytes', OUT[k + 1])
    b = re.search(r'(\d+) draws, (\d+) dispatch(?:es)?, (\d+) indirect', OUT[k + 2])
    return [int(x) for x in a.groups()] + [int(x) for x in b.groups()]


def route():
    s = Svg(760, 92, 'l110-route')
    boxes = [(170, ['Steps 1 to 5', 'recordings, counted'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (100, ['Step 7', 'the tally'], 'blue'), (120, ['Step 8', 'CPU-driven'], 'blue'), (120, ['Step 9', 'GPU-driven'], 'green'),
             (90, ['Step 10', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def streams():
    """Steps 1 and 2: the two recordings of Lesson 93's frame, command by command (make.out cases 1 and 2)."""
    gpu, cpu = counts(1), counts(2)
    assert gpu[0] == 12 and cpu[0] == 70
    s = Svg(760, 300, 'l110-streams')
    s.text(20, 18, 'what the CPU recorded for the same picture: a square for each command, in order', 12, INK, bold=True)
    kinds = {'P': ('blue', 'bind a pipeline'), 'S': ('purple', 'bind a set'), 'C': ('amber', 'push constants'),
             'D': ('green', 'draw'), 'X': ('red', 'dispatch'), 'I': ('green', 'indirect draw')}
    gstream = 'PSX' + 'PSI' * 3
    cstream = ''
    sizes = [10, 11, 11]                                         # visible: 10 triangles, 11 quads, 11 diamonds (Lesson 93)
    for n in sizes:
        cstream += 'PS' + 'CD' * n
    assert len(gstream) == gpu[0] and len(cstream) == cpu[0]
    assert cstream.count('P') == cpu[1] and cstream.count('C') * 4 == cpu[3] and cstream.count('D') == cpu[4]
    for row, (title, stream) in enumerate([(f'GPU-driven: {gpu[0]} commands', gstream), (f'CPU-driven, sorted: {cpu[0]} commands', cstream)]):
        y0 = 40 + row * 70
        s.text(20, y0 + 4, title, 11, INK, bold=True)
        c = 9
        for k, ch in enumerate(stream):
            fill, stroke, _ = COL[kinds[ch][0]]
            x, y = 20 + (k % 72) * (c + 1), y0 + 12 + (k // 72) * (c + 1)
            extra = ' stroke-width="2"' if ch in 'XI' else ' stroke-width="0.8"'
            s.parts.append(f'<rect x="{x}" y="{y}" width="{c}" height="{c}" fill="{fill}" stroke="{stroke}"{extra}/>')
    for k, key in enumerate('PSCDXI'):
        col, name = kinds[key]
        fill, stroke, _ = COL[col]
        s.parts.append(f'<rect x="{20 + (k % 3) * 220}" y="{196 + (k // 3) * 22}" width="12" height="12" fill="{fill}" stroke="{stroke}"/>')
        s.text(38 + (k % 3) * 220, 207 + (k // 3) * 22, name + (', heavy outline' if key in 'XI' else ''), 11, INK)
    s.text(20, 260, 'The same 32 objects drawn: CPU-driven, two commands for each, a push and a draw; GPU-driven, one indirect', 11, INK)
    s.text(20, 278, 'draw for each material, and the compute pass that wrote its commands. The two pictures differ in no pixel.', 11, INK)
    return s.html()


def growth():
    """Step 4: commands against the visible objects (make.out cases 2 and 4 CPU-driven, 1 and 5 GPU-driven)."""
    small, big, gpu, gpubig = counts(2), counts(4), counts(1), counts(5)
    assert small[0] == 6 + 2 * 32 and big[0] == 6 + 2 * 3200 and gpu[0] == 12 and gpubig[0] == 12
    s = Svg(760, 260, 'l110-growth')
    s.text(20, 18, 'commands recorded against visible objects: sorted, 6 + 2 for each object; GPU-driven, 12', 12, INK, bold=True)
    x0, y0, w, h = 80, 40, 620, 160
    s.line(x0, y0 + h, x0 + w, y0 + h).line(x0, y0, x0, y0 + h)
    X = lambda n: x0 + w * n / 3200  # noqa: E731
    Y = lambda c: y0 + h - h * c / 6406  # noqa: E731
    blue, green = COL["blue"][1], COL["green"][1]
    s.parts.append(f'<line x1="{X(32):.1f}" y1="{Y(small[0]):.1f}" x2="{X(3200):.1f}" y2="{Y(big[0]):.1f}" stroke="{blue}" stroke-width="2"/>')
    s.parts.append(f'<line x1="{X(32):.1f}" y1="{Y(gpu[0]):.1f}" x2="{X(3200):.1f}" y2="{Y(gpubig[0]):.1f}" stroke="{green}" stroke-width="2"/>')
    for n, c, col in [(32, small[0], blue), (3200, big[0], blue), (32, gpu[0], green), (3200, gpubig[0], green)]:
        s.parts.append(f'<circle cx="{X(n):.1f}" cy="{Y(c):.1f}" r="4" fill="{col}"/>')
    s.text(X(3200) - 4, Y(6406) - 8, f'3200 visible, CPU-driven: {big[0]} commands', 11, INK, 'end')
    s.parts.append(f'<line x1="{X(32) + 3:.1f}" y1="{Y(small[0]) - 5:.1f}" x2="{X(32) + 40:.1f}" y2="106" stroke="{SOFT}" stroke-width="1"/>')
    s.text(X(32) + 44, 104, f'32 visible, CPU-driven: {small[0]} commands', 11, INK)
    s.text(X(1600), Y(12) - 8, f'GPU-driven: {gpu[0]} at 32 visible, {gpubig[0]} at 3200', 11, '#1C4532', 'middle')
    s.text(x0, y0 + h + 18, '0', 10, SOFT, 'middle')
    s.text(X(3200), y0 + h + 18, '3200 visible', 10, SOFT, 'middle')
    s.text(x0 - 6, Y(6406) + 4, '6406', 10, SOFT, 'end')
    s.text(20, 244, 'Each point counted as a real recording made it. The times those recordings take are not measured here.', 11, INK)
    return s.html()


def bind():
    """Step 8: RecordCpuDriven, for each object: bind only when nothing is bound yet or the material changes."""
    return flow('l110-bind', [
        ('start', ['RecordCpuDriven(visible, pushBytes)', 'at first, no material is bound']),
        ('do', ['for each object, in the order given']),
        ('if', ['is nothing bound yet,', 'or another material than this one?'],
         ['bind its material\'s pipeline', 'bind its material\'s set', 'remember that material as bound'], 'purple', 'join'),
        ('do', ['push the constants', 'draw the object, one instance']),
        ('end', ['next object; at the end, return the list']),
    ], note='Sorted, the condition is true three times for the 32 objects; unsorted, 29 times (Step 3).').html()
