"""Lesson 09's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

def route():
    s = Svg(760, 92, 'l09-route')
    s.box(14, 22, 168, 50, ['Steps 1 to 5', 'light, from first ideas'], 'purple', 12, bold_first=True)
    s.arrow(184, 47, 200, 47)
    s.box(202, 22, 168, 50, ['Step 6', 'the task'], 'purple', 12, bold_first=True)
    s.arrow(372, 47, 388, 47)
    s.box(390, 22, 168, 50, ['Steps 7 to 9', 'questions, your shader'], 'blue', 12, bold_first=True)
    s.arrow(560, 47, 576, 47)
    s.box(578, 22, 168, 50, ['Step 10', '10 of 10 checks'], 'green', 12, bold_first=True)
    return s.html()

def lambert():
    """The same beam on a surface facing it, and on one tilted by 60 degrees: twice the area, half as bright."""
    s = Svg(760, 270, 'l09-lambert')
    # left: the beam, 60 wide, straight down onto a flat surface
    s.text(20, 22, 'Facing the light: the beam covers its own width', 13, '#1A202C', bold=True)
    for x in (120, 150, 180):
        s.arrow(x, 50, x, 150)
    s.line(50, 160, 250, 160, col='#2D3748')
    s.rect(120, 154, 60, 12, 'amber', rx=0)
    s.line(215, 160, 215, 108, col='#2B6CB0'); s.text(222, 116, 'N', 13, '#2B6CB0', bold=True)
    s.text(150, 200, 'cos 0 = 1: full brightness', 13, '#2D3748', 'middle')
    # right: the same beam on a surface tilted by 60 degrees covers 60 / cos 60 = 120 of it
    ox = 400
    s.text(ox, 22, 'Tilted by 60 degrees: twice the surface', 13, '#1A202C', bold=True)
    cx, cy = ox + 170, 125
    t60 = math.tan(math.radians(60))
    s.line(cx - 40, cy + 40 * t60, cx + 40, cy - 40 * t60, col='#2D3748')
    for dx in (-30, 0, 30):
        s.arrow(cx + dx, 30, cx + dx, cy - dx * t60 - 3)
    s.line(cx - 30, cy + 30 * t60, cx + 30, cy - 30 * t60, col='#C05621')
    # the normal, square to the surface, and the 60 degrees between it and the light's direction (straight up)
    nx, ny = -math.sin(math.radians(60)), -math.cos(math.radians(60))
    px, py = cx - 38, cy + 38 * t60                 # a point on the surface below the beam, clear of its arrows
    s.line(px, py, px + 56 * nx, py + 56 * ny, col='#2B6CB0')
    s.text(px + 56 * nx - 14, py + 56 * ny + 4, 'N', 13, '#2B6CB0', bold=True)
    s.line(px, py, px, py - 56, dashed=True)
    s.text(px - 4, py - 60, 'θ = 60° from the light', 12, '#2B6CB0', 'end')
    s.text(cx, 226, 'cos 60 = 0.5: half the light on each bit of surface', 13, '#2D3748', 'middle')
    s.text(20, 258, 'Brightness follows the cosine of the angle between the normal and the light: dot(N, L) for unit vectors.',
           13, '#2D3748')
    return s.html()

def halfway():
    """N, L, V and H at one point of a surface."""
    s = Svg(760, 240, 'l09-halfway')
    ox, oy = 230, 190
    s.line(40, oy, 420, oy, col='#2D3748')
    def coloured_arrow(x1, y1, x2, y2, col):
        # svgkit's arrow is always grey: this one is drawn in its label's colour, head and all
        mid = f'ah-{s.name}-{col[1:]}'
        s.parts.append(f'<defs><marker id="{mid}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" '
                       f'orient="auto"><path d="M0,0 L10,5 L0,10 z" fill="{col}"/></marker></defs>')
        s.parts.append(f'<line x1="{x1}" y1="{y1}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{col}" stroke-width="1.5" '
                       f'marker-end="url(#{mid})"/>')
    def ray(deg, length, label, col='#2D3748'):
        a = math.radians(deg)
        x, y = ox + length * math.cos(a), oy - length * math.sin(a)
        coloured_arrow(ox, oy, x, y, col)
        s.text(x + (8 if math.cos(a) >= 0 else -8), y - 4, label, 13, col, 'start' if math.cos(a) >= 0 else 'end', bold=True)
    s.arrow(ox, oy, ox, oy - 150)
    s.text(ox, oy - 158, 'N, the normal', 13, '#2D3748', 'middle', bold=True)
    ray(140, 140, 'L, to the light', '#C05621')
    ray(60, 140, 'V, to the camera', '#2B6CB0')
    ray(100, 110, 'H', '#6B46C1')
    tx = 450
    s.text(tx, 50, 'H: L + V, made unit length, halfway.', 13, '#2D3748')
    s.text(tx, 76, 'When N lines up with H, the light reflects', 13, '#2D3748')
    s.text(tx, 98, 'straight into the camera: the highlight.', 13, '#2D3748')
    s.text(tx, 128, 'dot(N, H) is the cosine of the angle between', 13, '#2D3748')
    s.text(tx, 150, 'them; raised to a power, it falls off fast:', 13, '#2D3748')
    s.text(tx, 172, 'a small spot instead of a broad glow.', 13, '#2D3748')
    return s.html()

def shorter():
    """Two unit normals 30 degrees apart, and the blend halfway between them."""
    s = Svg(760, 230, 'l09-shorter')
    ox, oy, r = 200, 200, 150
    s.path(f'M{ox - r},{oy} A{r},{r} 0 0 1 {ox + r},{oy}', arrow=False, dashed=True)
    for deg in (105, 75):
        a = math.radians(deg)
        s.arrow(ox, oy, ox + r * math.cos(a), oy - r * math.sin(a))
    m = r * math.cos(math.radians(15))
    s.arrow(ox, oy, ox, oy - m)
    s.line(ox + r * math.cos(math.radians(105)), oy - r * math.sin(math.radians(105)),
           ox + r * math.cos(math.radians(75)), oy - r * math.sin(math.radians(75)), col='#C05621')
    s.text(ox - 150, 222, 'unit length: the dashed circle', 12, '#4A5568')
    tx = 390
    s.text(tx, 50, 'Two vertex normals, length 1, 30 degrees apart.', 13, '#2D3748')
    s.text(tx, 76, 'Halfway between the vertices, the rasteriser blends', 13, '#2D3748')
    s.text(tx, 98, 'them: the average lies on the chord (orange),', 13, '#2D3748')
    s.text(tx, 120, 'inside the circle, cos 15 = 0.966 long.', 13, '#2D3748')
    s.text(tx, 150, 'Every dot product with it comes out too small,', 13, '#2D3748')
    s.text(tx, 172, 'and the 32nd power makes that much worse:', 13, '#2D3748')
    s.text(tx, 194, '0.966 to the 32nd is 0.33.', 13, '#742A2A', bold=True)
    return s.html()
