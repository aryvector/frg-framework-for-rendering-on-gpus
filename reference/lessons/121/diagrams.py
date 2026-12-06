"""Lesson 121's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l121-route')
    boxes = [(100, ['Steps 1 to 6', 'measured'], 'purple'), (62, ['Step 7', 'files'], 'grey'),
             (124, ['Steps 8 to 10', 'A: cards, leaf'], 'blue'), (114, ['Steps 11 to 13', 'A: two hits'], 'green'),
             (118, ['Steps 14 to 16', 'B: ball, normals'], 'blue'), (112, ['Steps 17 to 19', 'B: frame, shadow'], 'green'),
             (60, ['Step 20', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def flow():
    """Steps 1 and 3: what happens to a candidate on non-opaque geometry, and what each of the any-hit shader's choices does."""
    s = Svg(760, 250, 'l121-flow')
    s.text(20, 18, 'a ray meets a triangle that is not opaque: the any-hit shader decides what the hit is', 12, INK, bold=True)
    s.box(20, 50, 160, 50, ['a candidate', 'the ray crosses a triangle'], 'grey', 11, bold_first=True)
    s.box(240, 50, 160, 50, ['the any-hit shader', 'runs for it'], 'amber', 11, bold_first=True)
    s.arrow(182, 75, 238, 75)
    outs = [(30, 'ignoreIntersectionEXT', 'not a hit: traversal goes on behind it', 'green'),
            (98, 'returns', 'a hit, kept if the nearest; traversal goes on', 'blue'),
            (166, 'terminateRayEXT', 'a hit, and traversal ends at once', 'red')]
    for y, call, what, col in outs:
        s.box(460, y, 280, 52, [call, what], col, 11, bold_first=True)
        s.path(f'M 402 75 C 430 75, 430 {y + 26}, 458 {y + 26}')
    s.text(20, 150, 'Opaque geometry, or a ray flagged opaque, never runs it:', 11, INK, bold=True)
    s.text(20, 168, 'every candidate is a hit.', 11, INK)
    s.text(20, 200, 'The closest hit, once traversal ends, runs the', 11, INK)
    s.text(20, 218, 'closest-hit shader; none runs the miss shader.', 11, INK)
    return s.html()


def weights():
    """Steps 1 and 4: a triangle's barycentric weights, the two Vulkan reports and the one the shader works out."""
    s = Svg(760, 240, 'l121-weights')
    s.text(20, 18, 'the hit attributes: bary.x and bary.y, the weights of vertices 1 and 2; vertex 0\'s is what is left', 12, INK, bold=True)
    pts = [(80, 210), (300, 210), (190, 50)]
    cols = ['#E63333', '#33CC33', '#3366E6']
    s.parts.append(f'<polygon points="{pts[0][0]},{pts[0][1]} {pts[1][0]},{pts[1][1]} {pts[2][0]},{pts[2][1]}" fill="#EDF2F7" stroke="#4A5568" stroke-width="1.5"/>')
    # The cut bands: bary.x is constant along lines parallel to the edge from vertex 0 to vertex 2, 0 there and 1 at
    # vertex 1. Each band joins the point w of the way from vertex 0 to 1 and the point w of the way from vertex 2 to 1.
    def at(a, b, w):
        return (a[0] + w * (b[0] - a[0]), a[1] + w * (b[1] - a[1]))
    for k in range(4):
        w1, w2 = k / 4, k / 4 + 1 / 8
        quad = [at(pts[0], pts[1], w1), at(pts[2], pts[1], w1), at(pts[2], pts[1], w2), at(pts[0], pts[1], w2)]
        s.parts.append('<polygon points="' + ' '.join(f'{x:.1f},{y:.1f}' for x, y in quad)
                       + '" fill="#A0AEC0" fill-opacity="0.55" stroke="none"/>')
    for k, (x, y) in enumerate(pts):
        s.parts.append(f'<circle cx="{x}" cy="{y}" r="7" fill="{cols[k]}"/>')
        s.text(x + (-22 if k == 0 else 12), y + (4 if k < 2 else -4), f'vertex {k}', 11, INK, 'end' if k == 0 else 'start')
    s.text(124, 132, 'bary.x = 0', 10, SOFT, 'end')
    s.text(380, 70, 'w = (1 - bary.x - bary.y, bary.x, bary.y)', 11, INK, bold=True)
    s.text(380, 92, 'vertices 0, 1, 2: the three add up to 1', 11, SOFT)
    s.text(380, 126, 'colour = w: red at vertex 0, green at 1, blue at 2', 11, INK, bold=True)
    s.text(380, 148, 'and mixed in between', 11, SOFT)
    s.text(380, 182, 'the stripes: fract(bary.x x 4) below 0.5 ignored', 11, INK, bold=True)
    s.text(380, 204, 'eight bands, each an eighth of bary.x; the four shaded are cut', 11, SOFT)
    return s.html()


def fetch():
    """Steps 11 and 16: from the triangle hit to a value at the point hit: its three indices, their vertices, the blend."""
    s = Svg(760, 250, 'l121-fetch')
    s.text(20, 18, 'a hit shader is told which triangle and the two weights: it finds the corners itself', 12, INK, bold=True)
    s.box(20, 44, 150, 50, ['gl_PrimitiveID', 'the triangle, here 1'], 'amber', 11, bold_first=True)
    s.box(220, 34, 230, 70, ['the index buffer, 3 a triangle', '0 2 1 | 1 2 3', 'triangle 1: from 3 x 1, three of them'], 'grey', 11, bold_first=True)
    s.arrow(172, 69, 218, 69)
    s.box(500, 34, 240, 70, ['the vertex buffer, 8 floats each', 'position 3, normal 3, uv 2', 'vertex i from float 8 x i'], 'grey', 11, bold_first=True)
    s.arrow(452, 69, 498, 69)
    for k, x in enumerate((520, 600, 680)):
        s.box(x, 130, 70, 44, [f'corner {k}', f'v{k}'], 'blue', 11, bold_first=True)
        s.line(x + 35, 106, x + 35, 128)
    s.box(20, 196, 150, 44, ['hitAttributeEXT', 'bary = (b1, b2)'], 'amber', 11, bold_first=True)
    s.box(220, 196, 520, 44, ['the value at the point hit', 'v0 x (1 - b1 - b2) + v1 x b1 + v2 x b2'], 'green', 11, bold_first=True)
    s.arrow(172, 218, 218, 218)
    s.path('M 635 176 L 635 194')
    s.text(20, 130, 'the weights of corners 1 and 2;', 11, SOFT)
    s.text(20, 146, 'corner 0 has what is left:', 11, SOFT)
    s.text(20, 162, 'the three add up to 1', 11, SOFT)
    return s.html()


def level():
    """Step 11: the level by hand. A pixel covers an angle; at distance t that is a width; in texels, its log2 is the level."""
    s = Svg(760, 230, 'l121-level')
    s.text(20, 18, 'no neighbouring pixels in a ray tracing shader: the level comes from the distance', 12, INK, bold=True)
    s.parts.append('<circle cx="40" cy="130" r="5" fill="#4A5568"/>')
    s.text(20, 156, 'the eye', 11, SOFT)
    s.line(40, 130, 560, 90, col='#2B6CB0'); s.line(40, 130, 560, 170, col='#2B6CB0')
    s.text(300, 92, 'the angle one pixel covers (drawn far too wide)', 11, SOFT, 'middle')
    for x, h, lab in ((150, 17, 'near, t = 1.05'), (560, 80, 'far, t = 12.1')):
        s.line(x, 130 - h / 2, x, 130 + h / 2, col='#C05621')
        s.text(x, 130 + h / 2 + 18, lab, 11, INK, 'middle')
    s.text(600, 60, 'one pixel covers', 11, INK, bold=True)
    s.text(600, 76, 'pixel = 2 kTanHalf / height', 11, SOFT)
    s.text(600, 92, '= 0.00222 radians', 11, SOFT)
    s.text(600, 120, 'at distance t:', 11, INK, bold=True)
    s.text(600, 136, 't x pixel x 256 texels', 11, SOFT)
    s.text(600, 164, 'level = log2 of that', 11, INK, bold=True)
    s.text(600, 180, 'near: 0.60, level -0.74', 11, SOFT)
    s.text(600, 196, 'far: 6.89, level 2.78', 11, SOFT)
    return s.html()


def frame():
    """Step 17: the triangle's tangent frame from its edges, made square to the blended normal, B by handedness."""
    s = Svg(760, 250, 'l121-frame')
    s.text(20, 18, 'the frame: how the position moves as u grows, and as v grows, across this triangle', 12, INK, bold=True)
    p0, p1, p2 = (60, 210), (300, 190), (150, 60)
    s.parts.append(f'<polygon points="{p0[0]},{p0[1]} {p1[0]},{p1[1]} {p2[0]},{p2[1]}" fill="#EDF2F7" stroke="#4A5568" stroke-width="1.5"/>')
    s.arrow(p0[0], p0[1], p1[0] - 4, p1[1]); s.arrow(p0[0], p0[1], p2[0], p2[1] + 5)
    s.text(185, 218, 'e1 = p1 - p0', 11, INK, 'middle')
    s.text(30, 120, 'e2 = p2 - p0', 11, INK)
    for (x, y), lab in ((p0, 'p0'), (p1, 'p1'), (p2, 'p2')):
        s.parts.append(f'<circle cx="{x}" cy="{y}" r="5" fill="#2B6CB0"/>')
    s.text(48, 232, 'p0, uv0', 11, SOFT); s.text(292, 178, 'p1, uv1', 11, SOFT); s.text(160, 52, 'p2, uv2', 11, SOFT)
    s.box(340, 40, 400, 52, ['two edges, two equations', 'e1 = dP/du x d1.x + dP/dv x d1.y, and e2 the same with d2'], 'grey', 11, bold_first=True)
    s.box(340, 104, 400, 52, ['solved for dP/du and dP/dv', 'det = d1.x d2.y - d2.x d1.y; dP/du = (e1 d2.y - e2 d1.y) / det'], 'blue', 11, bold_first=True)
    s.box(340, 168, 190, 62, ['T', 'dP/du less its part', 'along N, length 1'], 'green', 11, bold_first=True)
    s.box(550, 168, 190, 62, ['B', 'cross(N, T), turned', 'round if against dP/dv'], 'green', 11, bold_first=True)
    s.arrow(540, 94, 540, 102); s.arrow(435, 158, 435, 166); s.arrow(645, 158, 645, 166)
    return s.html()
