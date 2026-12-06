"""Lesson 88's figures."""
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def measured(line_no):
    """(stride, [offsets]) from a make.out line 'std430: element 1 at N; members at a, b, c'."""
    m = re.search(r'element 1 at (\d+); members at (.*)$', OUT[line_no - 1])
    return int(m.group(1)), [int(x) for x in m.group(2).split(',')]


def route():
    s = Svg(760, 92, 'l88-route')
    boxes = [(150, ['Steps 1 to 5', 'layouts, measured'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (110, ['Step 7', 'the layout'], 'blue'), (110, ['Step 8', 'the records'], 'blue'),
             (110, ['Step 9', 'the comparison'], 'green'), (110, ['Step 10', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def bar(s, x0, y, scale, members, sizes, names, cols, stride):
    """One element's bytes: each member a box at its offset, the gaps hatched grey, the stride marked."""
    s.rect(x0, y, stride * scale, 26, 'grey', rx=0, dashed=True)
    for off, size, name, col in zip(members, sizes, names, cols):
        s.box(x0 + off * scale, y, size * scale, 26, [name], col, 10, rx=0)
    s.text(x0 + stride * scale + 6, y + 17, f'{stride}', 11, SOFT)


def vec3():
    """Steps 2 and 7: three pairs of members, where the shader put them (make.out 6, 9, 12)."""
    s = Svg(760, 220, 'l88-vec3')
    s.text(20, 18, 'where the shader put two members, one byte 10 pixels; dashed: the stride of an array of them', 12, INK, bold=True)
    rows = [(6, ['float', 'vec3'], [4, 12], ['blue', 'green'], 'C++, float then float[3]: 0 and 4'),
            (9, ['vec3', 'float'], [12, 4], ['green', 'blue'], 'C++: 0 and 12, the same'),
            (12, ['vec3', 'vec3'], [12, 12], ['green', 'green'], 'C++, two float[3]: 0 and 12')]
    for k, (line, names, sizes, cols, cpp) in enumerate(rows):
        stride, offs = measured(line)
        y = 40 + k * 60
        s.text(20, y + 17, ', then '.join(names), 12, INK, bold=True)
        bar(s, 170, y, 10, offs, sizes, names, cols, stride)
        s.text(170, y + 44, f'the shader: {offs[0]} and {offs[1]}, element 1 at {stride}; {cpp}', 11, INK)
    return s.html()


def record():
    """Steps 4 and 9: four scene records, 92 bytes in C++, read by a shader that steps by 96 (make.out 21, 47-52)."""
    s = Svg(760, 268, 'l88-record')
    stride, offs = measured(21)
    s.text(20, 18, 'the scene record: what C++ wrote without the padding, and where the shader read', 12, INK, bold=True)
    scale = 1.7
    x0 = 120
    s.text(20, 58, 'C++, 92 bytes', 12, INK, bold=True)
    s.text(20, 118, f'the shader, {stride}', 12, INK, bold=True)
    for e in range(4):
        s.box(x0 + e * 92 * scale, 40, 92 * scale - 2, 28, [f'record {e}'], 'blue', 11, rx=0)
    for e in range(3):
        s.box(x0 + e * stride * scale, 100, stride * scale - 2, 28, [f'element {e}'], 'green', 11, rx=0)
    s.rect(x0 + 3 * stride * scale, 100, 368 * scale - 3 * stride * scale, 28, 'red', rx=0, dashed=True)
    s.text(x0 + 3 * stride * scale + 4, 145, '80 bytes left', 11, '#742A2A')
    # element 1's material, at 96 + 88 = 184: record 2's first word in C++
    mx = x0 + (stride + offs[5]) * scale
    s.line(mx, 68, mx, 100, col='#C53030')
    s.text(mx + 4, 88, 'element 1\'s material: byte 184, record 2\'s first', 11, '#742A2A')
    lines = ['element 0: from byte 0 in both; read right',
             'element 1: from 96, where C++ wrote record 1 from 92: 4 bytes on; its material read 1065353216,',
             'the bits of 1.0, the first float of record 2\'s transform',
             'element 2: from 192, 8 bytes on, its last 12 bytes record 3\'s first;',
             'and length() 368 / 96 = 3: element 3 never read']
    for k, t in enumerate(lines):
        s.text(20, 176 + k * 18, t, 11, INK)
    return s.html()


def decides():
    """Step 5: what the engine computes, and what each part is for."""
    return flow('l88-decides', [
        ('start', ['the members of a struct, as GLSL declares them, and the block\'s rules']),
        ('do', ['LayoutStruct: each member\'s offset, the struct\'s alignment and size,', 'the size the stride of an array of them']),
        ('do', ['RecordsInBuffer: what length() says a buffer holds, whole records only']),
        ('do', ['CompareLayout: offsetof and sizeof against the layout: the count,', 'each offset, and the stride, said as what it moves']),
        ('end', ['every disagreement said, by a test, before records are uploaded']),
    ], main_w=520, side_w=200, size=12).html()
