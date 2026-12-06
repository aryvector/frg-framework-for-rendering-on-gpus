"""Lesson 22's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402


def route():
    s = Svg(760, 92, 'l22-route')
    s.box(10, 22, 186, 50, ['Steps 1 to 7', 'how vertices become shapes'], 'purple', 11, bold_first=True)
    s.arrow(197, 47, 207, 47)
    s.box(208, 22, 116, 50, ['Steps 8 to 10', 'counts, vertices'], 'blue', 11, bold_first=True)
    s.arrow(325, 47, 335, 47)
    s.box(336, 22, 132, 50, ['Step 11', 'the provoking vertex'], 'blue', 11, bold_first=True)
    s.arrow(469, 47, 479, 47)
    s.box(480, 22, 100, 50, ['Step 12', 'restart'], 'blue', 11, bold_first=True)
    s.arrow(581, 47, 591, 47)
    s.box(592, 22, 84, 50, ['Step 13', 'one rule'], 'blue', 11, bold_first=True)
    s.arrow(677, 47, 687, 47)
    s.box(688, 22, 62, 50, ['Step 14', '20/20'], 'green', 11, bold_first=True)
    return s.html()


def _dot(s, x, y, label, col='#2D3748', dx=0, dy=-8):
    """A vertex, and its number dx, dy from it (above by default): placed where no edge runs."""
    s.text(x, y + 4, '●', 12, col, 'middle')
    s.text(x + dx, y + dy + 4 if dy > 0 else y + dy, label, 11, '#2D3748', 'middle')


def topologies():
    """The same five vertices as a list, a strip and a fan."""
    s = Svg(760, 250, 'l22-topologies')
    s.text(20, 20, 'five vertices, three topologies, the vertices placed so each one\'s triangles show', 13, '#2D3748', bold=True)
    # a triangle list: 0 1 2, then 3 4 left over
    ox = 20
    s.text(ox, 48, 'list: 0 1 2; 3 and 4 make nothing', 11, '#2D3748')
    pts = {0: (ox + 20, 190), 1: (ox + 110, 190), 2: (ox + 65, 90), 3: (ox + 170, 190), 4: (ox + 200, 100)}
    s.path(f'M{pts[0][0]},{pts[0][1]} L{pts[1][0]},{pts[1][1]} L{pts[2][0]},{pts[2][1]} Z', arrow=False)
    for k, (x, y) in pts.items():
        _dot(s, x, y, str(k), dy=14 if y > 150 else -8)
    # a strip: 0 1 2, 1 3 2, 2 3 4
    ox = 270
    s.text(ox, 48, 'strip: 0 1 2, then 1 3 2, then 2 3 4', 11, '#2D3748')
    pts = {0: (ox + 10, 190), 1: (ox + 60, 90), 2: (ox + 110, 190), 3: (ox + 160, 90), 4: (ox + 210, 190)}
    for a, b, c in [(0, 1, 2), (1, 3, 2), (2, 3, 4)]:
        s.path(f'M{pts[a][0]},{pts[a][1]} L{pts[b][0]},{pts[b][1]} L{pts[c][0]},{pts[c][1]} Z', arrow=False)
    for k, (x, y) in pts.items():
        _dot(s, x, y, str(k), dy=14 if y > 150 else -8)
    # a fan: 1 2 0, 2 3 0, 3 4 0
    ox = 520
    s.text(ox, 48, 'fan: 1 2 0, then 2 3 0, then 3 4 0', 11, '#2D3748')
    c = (ox + 110, 190)
    pts = {0: c, 1: (ox + 10, 140), 2: (ox + 50, 75), 3: (ox + 170, 75), 4: (ox + 210, 140)}
    for a, b in [(1, 2), (2, 3), (3, 4)]:
        s.path(f'M{pts[a][0]},{pts[a][1]} L{pts[b][0]},{pts[b][1]} L{c[0]},{c[1]} Z', arrow=False)
    for k, (x, y) in pts.items():
        _dot(s, x, y, str(k), dy=14 if k == 0 else -8, dx=-10 if k == 1 else (10 if k == 4 else 0))
    s.text(20, 236, 'A list uses each vertex once; a strip and a fan reuse two from the triangle before: n vertices make n - 2 triangles.', 12, '#2D3748')
    return s.html()


def _walk(s, pts, order, dashed):
    """Arrows round a triangle, drawn a little inside it so a neighbour's arrows on a shared edge stay apart."""
    cx = sum(pts[k][0] for k in order) / 3
    cy = sum(pts[k][1] for k in order) / 3
    q = [(pts[k][0] + (cx - pts[k][0]) * 0.22, pts[k][1] + (cy - pts[k][1]) * 0.22) for k in order]
    for (ax, ay), (bx, by) in zip(q, q[1:] + q[:1]):
        s.arrow(round(ax, 1), round(ay, 1), round(bx - (bx - ax) * 0.1, 1), round(by - (by - ay) * 0.1, 1), dashed=dashed)


def winding():
    """Triangle 1 of a strip, in plain order and as Vulkan takes it, beside triangle 0."""
    s = Svg(760, 300, 'l22-winding')
    s.text(20, 20, 'triangle 1 of a strip: vertices 1, 2, 3 in plain order, or 1, 3, 2 as Vulkan takes them', 13, '#2D3748', bold=True)
    for ox, order, verdict, more, col in [(40, [1, 2, 3], 'edge 1-2 walked as triangle 0 walks it:', 'a back face, culled when back faces are', '#9B2C2C'),
                                          (420, [1, 3, 2], 'edge 1-2 walked the other way:', 'a front face, as triangle 0: drawn', '#22543D')]:
        pts = {0: (ox + 0, 180), 1: (ox + 80, 60), 2: (ox + 160, 180), 3: (ox + 240, 60)}
        for a, b in [(0, 1), (1, 2), (2, 0), (1, 3), (3, 2)]:
            s.line(pts[a][0], pts[a][1], pts[b][0], pts[b][1], col='#A0AEC0')
        _walk(s, pts, [0, 1, 2], True)
        _walk(s, pts, order, False)
        for k, (x, y) in pts.items():
            _dot(s, x, y, str(k), dy=14 if y > 100 else -8)
        s.text(ox, 218, ' '.join(str(k) for k in order) + ': ' + verdict, 11, col)
        s.text(ox, 234, more, 11, col)
    s.text(20, 258, 'Dashed arrows: triangle 0, vertices 0 1 2, taken as a front face. Solid arrows: triangle 1.', 11, '#4A5568')
    s.text(20, 274, 'Two neighbours go round the same way only when they walk their shared edge in opposite directions.', 11, '#4A5568')
    s.text(20, 290, 'Culled or drawn as in Step 3\'s measurement, where back faces are culled.', 11, '#4A5568')
    return s.html()


def adjacency():
    """A triangle with adjacency: six vertices, the triangle is the first, third and fifth."""
    s = Svg(760, 230, 'l22-adjacency')
    s.text(20, 20, 'a triangle with adjacency: vertices 0, 2 and 4 are the triangle; 1, 3 and 5 belong to its neighbours', 13, '#2D3748', bold=True)
    p = {0: (200, 180), 2: (380, 180), 4: (290, 60), 1: (290, 215), 3: (420, 90), 5: (160, 90)}
    s.path(f'M{p[0][0]},{p[0][1]} L{p[2][0]},{p[2][1]} L{p[4][0]},{p[4][1]} Z', arrow=False)
    for a, b, c in [(0, 1, 2), (2, 3, 4), (4, 5, 0)]:
        s.path(f'M{p[a][0]},{p[a][1]} L{p[b][0]},{p[b][1]} L{p[c][0]},{p[c][1]}', arrow=False, dashed=True)
    for k, (x, y) in p.items():
        _dot(s, x, y, str(k), '#2B6CB0' if k % 2 == 0 else '#718096', dy=14 if k in (0, 2) else -8)
    s.text(470, 90, 'Drawn: the triangle 0 2 4.', 12, '#2D3748')
    s.text(470, 110, 'Read only by a geometry shader:', 12, '#2D3748')
    s.text(470, 128, 'the far corner of each neighbouring', 12, '#2D3748')
    s.text(470, 146, 'triangle (dashed), for outlines', 12, '#2D3748')
    s.text(470, 164, 'and silhouettes.', 12, '#2D3748')
    return s.html()


def restart():
    """An index stream cut at the restart index into runs."""
    s = Svg(760, 170, 'l22-restart')
    s.text(20, 20, 'one indexed draw of 16-bit indices, primitive restart on: two strips', 13, '#2D3748', bold=True)
    idx = ['0', '1', '2', '3', '0xFFFF', '4', '5', '6', '7']
    x = 20
    for k, v in enumerate(idx):
        w = 92 if v == '0xFFFF' else 60
        col = 'red' if v == '0xFFFF' else ('blue' if k < 4 else 'purple')
        s.box(x, 40, w, 36, [v], col, 12)
        s.text(x + w / 2, 94, str(k), 11, '#4A5568', 'middle')
        x += w + 8
    s.text(20, 120, 'run 1: positions 0 to 3, a strip', 12, '#2A4365')
    s.text(272, 120, 'the restart index: no vertex', 12, '#742A2A')
    s.text(480, 120, 'run 2: positions 5 to 8, another strip', 12, '#44337A')
    s.text(20, 150, 'Numbers below the boxes: the position in the stream. Run 1 starts at 0 and has 4 indices; run 2 starts at 5 and has 4.', 11, '#4A5568')
    return s.html()


def stripadjacency():
    """A triangle strip with adjacency of 10 vertices: the even ones make the strip, the odd ones lie outside it."""
    s = Svg(760, 270, 'l22-stripadjacency')
    s.text(20, 20, 'a triangle strip with adjacency, 10 vertices, 3 triangles: even vertices make the strip, odd ones lie outside', 13, '#2D3748', bold=True)
    p = {0: (150, 190), 2: (250, 80), 4: (350, 190), 6: (450, 80), 8: (550, 190),
         1: (120, 105), 3: (250, 235), 5: (350, 45), 7: (450, 235), 9: (590, 105)}
    for a, b, c in [(0, 2, 4), (2, 6, 4), (4, 6, 8)]:
        s.path(f'M{p[a][0]},{p[a][1]} L{p[b][0]},{p[b][1]} L{p[c][0]},{p[c][1]} Z', arrow=False)
    for a, m, b in [(0, 1, 2), (0, 3, 4), (2, 5, 6), (4, 7, 8), (6, 9, 8)]:
        s.path(f'M{p[a][0]},{p[a][1]} L{p[m][0]},{p[m][1]} L{p[b][0]},{p[b][1]}', arrow=False, dashed=True)
    for k, (x, y) in p.items():
        _dot(s, x, y, str(k), '#2B6CB0' if k % 2 == 0 else '#718096', dy=14 if k in (0, 4, 8) else -8)
    s.text(620, 150, 'triangle 0: 0 2 4', 12, '#2D3748')
    s.text(620, 168, 'triangle 1: 2 6 4', 12, '#2D3748')
    s.text(620, 186, 'triangle 2: 4 6 8', 12, '#2D3748')
    s.text(20, 262, 'Triangle 1 is {2, 5, 6, 8, 4, 0}: across 2-6 the odd vertex 5; across 6-4 vertex 8 of triangle 2; across 4-2 vertex 0 of triangle 0.', 11, '#4A5568')
    return s.html()
