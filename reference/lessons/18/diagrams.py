"""Lesson 18's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 92, 'l18-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 6', 'viewports, layers, coordinates'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 225, 47)
    s.box(226, 22, 186, 50, ['Steps 7 and 8', 'the mechanism, in numbers'], 'blue', 11, bold_first=True)
    s.arrow(413, 47, 427, 47)
    s.box(428, 22, 184, 50, ['Step 9', 'your shader, no lines given'], 'blue', 11, bold_first=True)
    s.arrow(613, 47, 627, 47)
    s.box(628, 22, 122, 50, ['Step 10', '14 and 3 checks'], 'green', 11, bold_first=True)
    return s.html()


def split():
    """One draw of two instances, one into each viewport (drawn to scale: 160 by 200 each)."""
    s = Svg(760, 264, 'l18-split')
    s.text(20, 20, 'one draw, two instances, two viewports: the checks\' 320 by 200 picture, drawn to scale', 13, '#2D3748', bold=True)
    s.box(20, 44, 250, 60, ['vkCmdDraw(cb, 3, 2, 0, 0)', '3 vertices, 2 instances, from 0'], 'grey', 11, bold_first=True)
    s.box(20, 124, 250, 60, ['the vertex shader', 'gl_ViewportIndex = gl_InstanceIndex'], 'purple', 11, bold_first=True)
    s.arrow(145, 105, 145, 122)
    s.rect(420, 40, 160, 200, 'amber', rx=2)
    s.rect(580, 40, 160, 200, 'blue', rx=2)
    s.text(500, 130, 'viewport 0', 12, '#652B19', 'middle', bold=True)
    s.text(500, 148, 'x 0 to 159', 11, '#652B19', 'middle')
    s.text(660, 130, 'viewport 1', 12, '#2A4365', 'middle', bold=True)
    s.text(660, 148, 'x 160 to 319', 11, '#2A4365', 'middle')
    s.path('M 271 140 L 418 140')
    s.text(290, 132, 'instance 0', 11, '#2D3748')
    s.path('M 271 170 L 400 170 L 400 254 L 660 254 L 660 242')
    s.text(290, 162, 'instance 1', 11, '#2D3748')
    return s.html()


def stages():
    """Where in the pipeline the index is chosen, used and read."""
    s = Svg(760, 116, 'l18-stages')
    s.text(20, 20, 'who writes the index, who uses it, who can read it', 13, '#2D3748', bold=True)
    steps = [('vertex shader', 'writes', 'gl_ViewportIndex', 'purple'),
             ('(or the last', 'stage before', 'the rasteriser)', 'grey'),
             ('viewport', 'transform: the', 'chosen rectangle', 'blue'),
             ('scissor:', 'the chosen', 'viewport\'s own', 'blue'),
             ('fragment', 'shader: reads', 'gl_ViewportIndex', 'green')]
    for i, (a, b, c, col) in enumerate(steps):
        x = 20 + i * 146
        s.box(x, 40, 136, 62, [a, b, c], col, 11)
        if i < len(steps) - 1:
            s.arrow(x + 137, 71, x + 145, 71)
    return s.html()


def coords():
    """gl_FragCoord against v_uv in the right viewport."""
    s = Svg(760, 250, 'l18-coords')
    s.text(20, 20, 'two answers to "where am I?" for a fragment in the right viewport', 13, '#2D3748', bold=True)
    s.rect(20, 40, 320, 200, 'grey', rx=2)
    s.rect(180, 40, 160, 200, 'blue', rx=2)
    s.text(100, 140, 'viewport 0', 11, '#4A5568', 'middle')
    s.text(260, 64, 'viewport 1', 11, '#2A4365', 'middle', bold=True)
    s.rect(256, 136, 8, 8, 'red', rx=1)
    s.text(260, 166, '(240, 100)', 11, '#2D3748', 'middle')
    s.text(370, 90, 'gl_FragCoord.xy: (240.5, 100.5)', 12, '#2D3748', bold=True)
    s.text(370, 108, 'counted across the whole framebuffer', 12, '#2D3748')
    s.text(370, 160, 'v_uv: (0.503, 0.5025)', 12, '#2D3748', bold=True)
    s.text(370, 178, '0 to 1 across this viewport', 12, '#2D3748')
    return s.html()


def checks():
    """Where the checks look, in the left viewport and across the split, drawn to scale (1.5 screen units a pixel)."""
    s = Svg(760, 372, 'l18-checks')
    k, ox, oy = 1.5, 20, 40
    X = lambda x: ox + x * k
    Y = lambda y: oy + y * k
    s.text(20, 22, 'where the checks look: the left viewport, and the split, to scale', 13, '#2D3748', bold=True)
    s.rect(X(0), Y(0), 160 * k, 200 * k, 'amber', rx=0)
    s.rect(X(160), Y(0), 30 * k, 200 * k, 'blue', rx=0)
    cx, cy = X(80), Y(100)
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{40 * k}" fill="#FFFFFF" stroke="#2D3748" stroke-width="1.5"/>')
    s.parts.append(f'<ellipse cx="{cx}" cy="{cy}" rx="{40 * k}" ry="{50 * k}" fill="none" stroke="#C53030" '
                   f'stroke-width="1.5" stroke-dasharray="4 3"/>')
    s.rect(cx - 40 * k, cy - 40 * k, 80 * k, 80 * k, 'grey', rx=0, dashed=True)
    s.parts[-1] = s.parts[-1].replace('fill="#EDF2F7"', 'fill="none"').replace('stroke="#718096"', 'stroke="#6B46C1"')
    # each checked pixel at its centre: green must be white, red must keep the viewport's colour
    pts = [('A', 80, 100, 'g', 6, -6), ('B', 119, 100, 'g', -9, -10), ('C', 80, 139, 'g', 6, -4), ('D', 120, 100, 'r', 6, 14),
           ('E', 80, 145, 'r', 6, 14), ('F', 110, 130, 'r', 6, 4), ('G', 150, 100, 'r', -14, -6),
           ('H', 152, 180, 'r', -14, 4), ('I', 168, 180, 'r', 6, 4)]
    for name, x, y, c, dx, dy in pts:
        col = '#2F855A' if c == 'g' else '#C53030'
        px, py = X(x + 0.5), Y(y + 0.5)
        s.parts.append(f'<circle cx="{px:.2f}" cy="{py:.2f}" r="3" fill="{col}"/>')
        s.text(round(px + dx, 1), round(py + dy, 1), name, 11, col, bold=True)
    L = 330
    rows = [('Green dots: must be white', '#1C4532', True),
            ('A, B and C', '#2D3748', False),
            ('', '', False),
            ('Red dots: must keep the viewport\'s colour', '#742A2A', True),
            ('D, E, F and G; H orange and I blue', '#2D3748', False),
            ('', '', False),
            ('Dashed red: the ellipse a radius in v_uv units draws.', '#2D3748', False),
            ('Dashed purple: the square of comparing across and', '#2D3748', False),
            ('down apart, each with 40.', '#2D3748', False),
            ('', '', False),
            ('B and D are one pixel apart, so they share a dot here.', '#4A5568', False)]
    for i, (txt, col, bold) in enumerate(rows):
        if txt:
            s.text(L, 56 + i * 20, txt, 12, col, bold=bold)
    return s.html()


def layers():
    """gl_Layer: one draw into several layers of one image."""
    s = Svg(760, 216, 'l18-layers')
    s.text(20, 20, 'gl_Layer: the same idea, for the array layers of one image', 13, '#2D3748', bold=True)
    for i in range(4):
        s.rect(40 + i * 18, 40 + i * 14, 150, 100, ['blue', 'purple', 'green', 'amber'][i], rx=2)
    s.text(140, 200, 'an image with 4 array layers', 11, '#4A5568', 'middle')
    s.text(300, 88, 'gl_Layer = 2', 12, '#2D3748', bold=True)
    s.text(300, 106, 'this primitive is drawn into layer 2 of the four', 12, '#2D3748')
    s.text(300, 124, '(layers 0 to 3), and into no other', 12, '#2D3748')
    return s.html()
