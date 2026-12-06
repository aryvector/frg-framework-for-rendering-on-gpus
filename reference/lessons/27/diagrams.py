"""Lesson 27's figures."""
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'
HERE = Path(__file__).resolve().parent


def texel_fill(i, j=0):
    """The colour of texel (i, j) in shader-specs/texels.png: rgb(16 + 32 i, 16 + 32 j, 96)."""
    return f'rgb({16 + 32 * i},{16 + 32 * j},96)'


def cell(s, x, y, w, h, i, j=0, label=None):
    """One texel drawn in its own colour, with its column number (or a label) in white."""
    fill = '#1A202C' if i is None else texel_fill(i, j)
    s.parts.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" fill="{fill}" stroke="#FFFFFF" '
                   f'stroke-width="1"/>')
    t = label if label is not None else ('B' if i is None else str(i))
    s.parts.append(f'<text x="{x + w / 2:.1f}" y="{y + h / 2 + 4:.1f}" text-anchor="middle" font-size="11" '
                   f'fill="#FFFFFF">{t}</text>')


def route():
    s = Svg(760, 92, 'l27-route')
    s.box(10, 22, 170, 50, ['Steps 1 to 8', 'coordinates, measured'], 'purple', 12, bold_first=True)
    s.arrow(182, 47, 196, 47)
    s.box(198, 22, 110, 50, ['Step 9', 'the task'], 'grey', 12, bold_first=True)
    s.arrow(310, 47, 324, 47)
    s.box(326, 22, 270, 50, ['Steps 10 to 12', 'the wrap, six numbers, your shader'], 'blue', 12, bold_first=True)
    s.arrow(598, 47, 612, 47)
    s.box(614, 22, 136, 50, ['Step 13', '16 and 4 checks'], 'green', 12, bold_first=True)
    return s.html()


def coords():
    """One row of eight texels: the coordinate s, u = s x 8, and the texel floor(u)."""
    s = Svg(760, 200, 'l27-coords')
    s.text(20, 20, 'one row of an 8-texel image: s runs from 0 to 1 across it, and nearest reads the texel floor(s x 8)',
           13, INK, bold=True)
    x0, y, w = 60, 52, 640
    tw = w / 8
    for i in range(8):
        cell(s, x0 + i * tw, y, tw, 40, i)
    for k in range(9):
        x = x0 + k * tw
        s.line(x, y + 40, x, y + 52, col=INK)
        s.text(x, y + 66, f'{k}/8', 11, INK, 'middle')
        s.text(x, y + 82, f'{k}', 10, SOFT, 'middle')
    s.text(x0 - 26, y + 66, 's', 11, INK, 'end')
    s.text(x0 - 26, y + 82, 's x 8', 10, SOFT, 'end')
    # a centre
    cx = x0 + 3.5 * tw
    s.line(cx, y - 8, cx, y, col=RED)
    s.text(cx, y - 12, 'the centre of texel 3: s = 3.5/8', 10, RED, 'middle')
    s.text(20, 168, 'Texel i covers s from i/8 up to (i + 1)/8, and its centre is at (i + 0.5)/8. A coordinate exactly on an', 12, INK)
    s.text(20, 186, 'edge belongs to the texel to its right: s = 3/8 gives floor(3.0), which is 3.', 12, INK)
    return s.html()


def origin():
    """Where (0, 0) is: Vulkan's first texel at the top, OpenGL's at the bottom."""
    s = Svg(760, 200, 'l27-origin')
    s.text(20, 20, 'the same coordinate, two conventions: which row of the picture is t = 0?', 13, INK, bold=True)
    for x, title, top in [(70, 'Vulkan and glTF: t = 0 at the top', True), (450, 'OpenGL: t = 0 at the bottom', False)]:
        s.text(x + 120, 46, title, 12, INK, 'middle', bold=True)
        cw = 30
        for j in range(4):
            for i in range(8):
                row = j if top else 3 - j      # which of the image's first four rows sits here on screen
                cell(s, x + i * cw, 60 + j * 26, cw, 26, i, row, label='')
        oy = 60 if top else 60 + 4 * 26
        s.parts.append(f'<circle cx="{x}" cy="{oy}" r="5" fill="{RED}"/>')
        s.text(x - 8, oy + 4, '(0, 0)', 11, RED, 'end')
        s.text(x + 120, 186, 'the picture\'s ' + ('top' if top else 'bottom') + ' row is the first in memory', 11, INK, 'middle')
    return s.html()


def _measured_modes():
    """The texel columns make.out measured for each address mode, so the figure is the measurement."""
    out = {}
    for line in (HERE / 'renders' / 'make.out').read_text().splitlines():
        m = re.match(r'\s+(repeat|mirror|clamp|border|mirrorclamp)\s+([-\d |]+)$', line)
        if m:
            out[m.group(1)] = [None if c == '-' else int(c) for c in m.group(2).replace('|', ' ').split()]
    return out


def _formula(mode, i, n=8):
    mirror = (lambda a: a if a >= 0 else -(1 + a))
    if mode == 'repeat': return i % n
    if mode == 'mirror': return (n - 1) - mirror((i % (2 * n)) - n)
    if mode == 'clamp': return min(max(i, 0), n - 1)
    if mode == 'border': c = min(max(i, -1), n); return None if c in (-1, n) else c
    if mode == 'mirrorclamp': return min(max(mirror(i), 0), n - 1)


def modes():
    """The five address modes over u from -8 to 16 (s from -1 to 2), as measured, and as the specification's formulas."""
    names = [('repeat', 'REPEAT'), ('mirror', 'MIRRORED_REPEAT'), ('clamp', 'CLAMP_TO_EDGE'),
             ('border', 'CLAMP_TO_BORDER'), ('mirrorclamp', 'MIRROR_CLAMP_TO_EDGE')]
    got = _measured_modes()
    for key, _ in names:
        want = [_formula(key, i) for i in range(-8, 16)]
        assert got[key] == want, f'{key}: measured {got[key]}, the formula gives {want}'
    s = Svg(760, 300, 'l27-modes')
    s.text(20, 20, 'the texel column read for i = -8 to 15 (s from -1 to 2), measured on the course\'s GPU', 13, INK, bold=True)
    x0, cw, ch = 190, 23, 26
    for c, i in enumerate(range(-8, 16)):
        s.text(x0 + c * cw + cw / 2, 46, str(i), 9, SOFT, 'middle')
    for r, (key, label) in enumerate(names):
        y = 54 + r * 38
        s.text(180, y + 17, label, 11, INK, 'end')
        for c, col in enumerate(got[key]):
            cell(s, x0 + c * cw, y, cw, ch, col)
    for k in (8, 16):
        s.line(x0 + k * cw, 50, x0 + k * cw, 54 + 4 * 38 + ch + 4, dashed=True, col=INK)
    s.text(x0 + 4 * cw, 262, 's below 0', 11, SOFT, 'middle')
    s.text(x0 + 12 * cw, 262, 's from 0 to 1: the image', 11, SOFT, 'middle')
    s.text(x0 + 20 * cw, 262, 's above 1', 11, SOFT, 'middle')
    s.text(20, 288, 'B is the border colour (opaque black here). Every row equals the specification\'s formula for that mode.', 12, INK)
    return s.html()


def seam():
    """Linear filtering at s = 0: repeat blends in the far edge, clamp does not."""
    s = Svg(760, 196, 'l27-seam')
    s.text(20, 20, 'linear filtering at s = 0 reads a texel either side of it: the address mode says which', 13, INK, bold=True)
    for k, (x, title, left, value) in enumerate([(40, 'REPEAT: column -1 is column 7', 7, '(240 + 16) / 2 = 128'),
                                                 (420, 'CLAMP_TO_EDGE: column -1 is column 0', 0, '(16 + 16) / 2 = 16')]):
        s.text(x + 150, 46, title, 12, INK, 'middle', bold=True)
        cell(s, x + 40, 60, 60, 40, left, label=f'col {left}')
        cell(s, x + 100, 60, 60, 40, 0, label='col 0')
        cell(s, x + 160, 60, 60, 40, 1, label='col 1')
        s.line(x + 100, 52, x + 100, 108, col=RED)
        s.text(x + 100, 124, 's = 0: half of each', 11, RED, 'middle')
        s.text(x + 150, 146, 'red read: ' + value, 12, INK, 'middle')
    s.text(20, 176, 'Measured: 128 with repeat, 16 with clamp. Column -1 is read at every s below 0.5/8, the first centre:', 12, INK)
    s.text(20, 192, 'with repeat, the whole band from s = 0 to 0.5/8 blends in the opposite edge.', 12, INK)
    return s.html()


def atlas():
    """Two images in one atlas: a linear sample at the boundary blends the neighbour in."""
    s = Svg(760, 200, 'l27-atlas')
    s.text(20, 20, 'an atlas: two 4-texel images side by side in one 8-texel texture', 13, INK, bold=True)
    x0, tw = 80, 75
    for i in range(8):
        cell(s, x0 + i * tw, 44, tw, 40, i)
    s.parts.append(f'<rect x="{x0:.1f}" y="40" width="{4 * tw:.1f}" height="48" fill="none" stroke="#2B6CB0" stroke-width="2.5"/>')
    s.parts.append(f'<rect x="{x0 + 4 * tw:.1f}" y="40" width="{4 * tw:.1f}" height="48" fill="none" stroke="#2F855A" '
                   f'stroke-width="2.5"/>')
    s.text(x0 + 2 * tw, 104, 'image A: s from 0 to 4/8', 11, '#2B6CB0', 'middle')
    s.text(x0 + 6 * tw, 104, 'image B: s from 4/8 to 1', 11, '#2F855A', 'middle')
    bx = x0 + 4 * tw
    s.line(bx, 36, bx, 92, col=RED)
    s.text(bx, 122, 's = 4/8, A\'s right edge: linear reads columns 3 and 4, red 128 (measured)', 11, RED, 'middle')
    ix = x0 + 3.5 * tw
    s.line(ix, 30, ix, 44, dashed=True, col=INK)
    s.line(ix, 84, ix, 96, dashed=True, col=INK)
    s.text(20, 152, 'At s = 3.5/8 (dashed), the centre of A\'s last texel, linear reads column 3 alone; nearer the edge, some of 4.', 12, INK)
    s.text(20, 170, 'Keeping A\'s coordinates between 0.5/8 and 3.5/8, half a texel in from each edge, keeps B out.', 12, INK)
    s.text(20, 188, 'Address modes cannot help: they act at the texture\'s edges, and this edge is inside it.', 12, INK)
    return s.html()


def mirror():
    """Mirrored repeat, the specification's formula, worked in three parts."""
    return flow('l27-mirror', [
        ('start', ['mirrored repeat of a texel number i', 'n is the size: 8 here']),
        ('do', ['first: i mod 2n, less n', 'i mod 16 is 0 to 15; less 8, it is -8 to 7']),
        ('do', ['then: mirror it', '-8 to -1 give 7 down to 0; 0 to 7 stay 0 to 7']),
        ('end', ['last: n - 1, less that', 'i from 0 to 7 gives i itself; 8 to 15, and -8 to -1, give 7 down to 0']),
    ], main_w=560, side_w=150, size=12)


def task():
    """The nine copies: repeat across, mirrored repeat down."""
    s = Svg(760, 270, 'l27-task')
    s.text(20, 20, 'uv from -1 to 2: nine copies of the texture, wrapped as REPEAT across and MIRRORED_REPEAT down', 13, INK,
           bold=True)
    x0, y0, cw = 230, 36, 66
    for r in range(3):
        for c in range(3):
            x, y = x0 + c * cw, y0 + r * cw
            flipped = r != 1
            col = 'blue' if (r, c) == (1, 1) else 'grey'
            s.box(x, y, cw - 4, cw - 4, ['upside', 'down'] if flipped else ['as it', 'is'], col, 11)
    s.arrow(x0 - 30, y0 + 1.5 * cw, x0 - 6, y0 + 1.5 * cw)
    s.text(x0 - 34, y0 + 1.5 * cw + 4, 'across: each copy the same', 11, INK, 'end')
    s.text(x0 + 3 * cw + 8, y0 + 0.5 * cw + 4, 'above: mirrored', 11, INK)
    s.text(x0 + 3 * cw + 8, y0 + 1.5 * cw + 4, 'the texture, once (blue)', 11, INK)
    s.text(x0 + 3 * cw + 8, y0 + 2.5 * cw + 4, 'below: mirrored', 11, INK)
    s.text(20, 250, 'Each copy is 80 by 80 pixels, each texel 10 by 10. Every texel read with texelFetch, wrapped by your code.', 12, INK)
    return s.html()

