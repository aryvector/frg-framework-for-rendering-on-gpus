"""Lesson 84's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l84-route')
    boxes = [(150, ['Steps 1 to 5', 'measured, decided'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (100, ['Step 7', 'support'], 'blue'), (100, ['Step 8', 'the place'], 'blue'),
             (100, ['Step 9', 'the commands'], 'green'), (100, ['Step 10', 'from a query'], 'green'), (70, ['Step 11', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def condition():
    """Steps 1 to 3: a command buffer with a condition in it (renders/make.out 4-21)."""
    s = Svg(760, 220, 'l84-condition')
    s.text(20, 18, 'one command buffer; the predicate, a 32-bit value in a buffer, is read when the commands run', 12, INK, bold=True)
    cmds = [('draw 0', 'grey', 70), ('draw 1', 'grey', 70), ('begin: buffer, offset', 'amber', 160), ('draw 2', 'blue', 70),
            ('draw 3', 'blue', 70), ('end', 'amber', 60)]
    x = 20
    for name, col, w in cmds:
        s.box(x, 34, w, 32, [name], col, 12)
        x += w + 8
    s.text(20, 92, 'grey: always run; blue: run only as the predicate says', 12, INK)
    rows = [('predicate 1, or 256', 'draws 2 and 3 run'), ('predicate 0', 'draws 2 and 3 are skipped'),
            ('predicate 0, INVERTED', 'draws 2 and 3 run')]
    for k, (p, what) in enumerate(rows):
        y = 106 + k * 30
        s.box(20, y, 200, 24, [p], 'amber', 11)
        s.text(232, y + 16, what, 12, INK)
    s.text(20, 212, 'inside a condition of 0: a dispatch and a clear of the attachment were skipped too; a fill ran', 12, INK)
    return s.html()


def from_query():
    """Steps 4 and 10: the predicate written on the GPU from an occlusion query."""
    return flow('l84-query', [
        ('start', ['inside the rendering: the object\'s box drawn in an occlusion query']),
        ('do', ['the rendering ended; vkCmdCopyQueryPoolResults: the count,', '32 bits, into the predicate; WAIT on the GPU']),
        ('do', ['a barrier: COPY\'s TRANSFER_WRITE, then', 'CONDITIONAL_RENDERING\'s CONDITIONAL_RENDERING_READ']),
        ('do', ['the rendering begun again; the object inside a condition', 'on the predicate']),
        ('end', ['drawn if its box passed a sample; the CPU read nothing']),
    ], main_w=470, side_w=200, size=12).html()
