"""Lesson 87's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l87-route')
    boxes = [(138, ['Steps 1 to 7', 'captures, measured'], 'purple'), (60, ['Step 8', 'the file'], 'grey'),
             (78, ['Step 9', 'support'], 'blue'), (80, ['Step 10', 'counting'], 'blue'), (80, ['Step 11', 'the rules'], 'blue'),
             (104, ['Step 12', 'the commands'], 'green'), (86, ['Step 13', 'the barrier'], 'green'), (62, ['Step 14', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def capture():
    """Step 1: where a capture sits in the pipeline."""
    s = Svg(760, 250, 'l87-capture')
    s.box(20, 30, 140, 50, ['vertex shader', 'out vec4 captured'], 'blue', 12, bold_first=True)
    s.arrow(162, 55, 196, 55)
    s.box(198, 30, 170, 50, ['primitive assembly', 'strips split up'], 'grey', 12, bold_first=True)
    s.arrow(370, 55, 404, 55)
    s.box(406, 30, 150, 50, ['rasterizer', 'or discard'], 'grey', 12, bold_first=True)
    s.arrow(558, 55, 592, 55)
    s.box(594, 30, 146, 50, ['fragments', 'pixels'], 'grey', 12, bold_first=True)
    s.path('M 283 82 L 283 130', dashed=False)
    s.box(150, 132, 270, 54, ['capture binding 0', 'xfb_buffer 0, xfb_offset 0, xfb_stride 16'], 'amber', 12, bold_first=True)
    s.text(440, 152, 'whole primitives, one after another,', 12, INK)
    s.text(440, 170, 'each vertex 16 bytes', 12, INK)
    s.text(20, 214, 'Between Begin and End, inside a rendering, every whole primitive of every draw is written there as well as drawn.', 12, INK)
    s.text(20, 234, 'With the rasterizer discarding, it is only written: the GPU used for its vertex work alone.', 12, INK)
    return s.html()


def strips():
    """Step 2: a strip and a fan of 5 vertices, as they were captured (renders/make.out 16-23)."""
    s = Svg(760, 230, 'l87-strips')
    rows = [('a triangle strip of 5', [('0 1 2', 'blue'), ('1 3 2', 'green'), ('2 3 4', 'blue')]),
            ('a triangle fan of 5', [('1 2 0', 'blue'), ('2 3 0', 'green'), ('3 4 0', 'blue')]),
            ('a line strip of 4', [('0 1', 'blue'), ('1 2', 'green'), ('2 3', 'blue')])]
    for k, (name, prims) in enumerate(rows):
        y = 22 + k * 56
        s.text(20, y + 26, name, 12, INK, bold=True)
        x = 200
        for text, col in prims:
            w = 46 * len(text.split())
            s.box(x, y, w, 40, [text], col, 13)
            x += w + 6
    s.text(20, 196, 'Each line or triangle written on its own, a strip of n vertices as n - 2 triangles of 3: 9 vertices, not 5.', 12, INK)
    s.text(20, 216, 'Here each in Lesson 22\'s order; which vertex comes first may differ on another GPU, the winding kept.', 12, INK)
    return s.html()


def fit():
    """Step 3: three triangles into 100 bytes (renders/make.out 36-43)."""
    s = Svg(760, 200, 'l87-fit')
    s.text(20, 18, 'the binding: 100 bytes, room for 6.25 vertices of 16 bytes', 12, INK, bold=True)
    for v in range(9):
        x = 20 + v * 64
        if v < 6:
            s.box(x, 30, 60, 36, [f'vertex {v}'], 'blue' if v < 3 else 'green', 11)
        else:
            s.box(x, 30, 60, 36, [f'vertex {v}'], 'grey', 11, dashed=True)
    s.line(20 + 100 * 64 / 16, 24, 20 + 100 * 64 / 16, 74, dashed=True, col='#C53030')
    s.text(20 + 100 * 64 / 16 + 6, 88, 'byte 100', 11, '#C53030')
    s.text(20, 120, 'the first triangle (vertices 0 to 2) and the second (3 to 5) written, 96 bytes; the third does not fit', 12, INK)
    s.text(20, 140, 'whole, so none of it is written. The query: 2 primitives written, 3 needed. The counter: 96.', 12, INK)
    s.text(20, 172, 'Nothing reports the loss but the query: compare written with needed.', 12, INK, bold=True)
    return s.html()


def resume():
    """Steps 4 and 13: a capture continued from its counter, then drawn by its byte count."""
    return flow('l87-resume', [
        ('start', ['capture 1: 6 vertices; End writes the counter: 96']),
        ('do', ['the barrier: the counter written, then read']),
        ('do', ['capture 2 begun from the counter: it writes from byte 96;', '3 more vertices; End writes 144']),
        ('do', ['the barrier: the capture and the counter, then the vertex input', 'and the indirect command read']),
        ('end', ['vkCmdDrawIndirectByteCountEXT: (144 - 0) / 16 = 9 vertices,', 'read from the capture; the CPU read nothing']),
    ], main_w=470, side_w=200, size=12).html()
