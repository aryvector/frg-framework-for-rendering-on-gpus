"""Lesson 130's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, COL, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l130-route')
    boxes = [(140, ['Steps 1 to 6', 'measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (214, ['Steps 8 to 13', 'App A: mirror balls'], 'blue'), (214, ['Steps 14 to 19', 'App B: neon'], 'green'),
             (66, ['Step 20', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def mirror():
    """Steps 1 and 9: the camera's ray, the reflection ray from the offset origin, and the mistaken direction."""
    s = Svg(760, 300, 'l130-mirror')
    s.text(20, 18, 'seen from the side: the camera\'s ray meets the floor; the reflection ray leaves at the same angle', 12, INK, bold=True)
    s.line(40, 220, 720, 220, col=INK)
    s.text(724, 224, 'floor', 11, INK)
    s.rect(60, 54, 14, 14, 'grey', rx=7)
    s.text(80, 58, 'camera', 11, INK)
    hx, hy = 330, 220
    s.arrow(70, 66, hx - 2, hy - 2)
    s.text(150, 100, 'dir', 11, INK)
    s.arrow(hx, hy, hx, 170)
    s.text(hx + 6, 176, 'n', 11, INK)
    s.arrow(hx, hy - 4, 560, 84)                   # the mirror angle: 154 up over 260 across, as the ray came in
    s.text(380, 110, 'reflect(dir, n)', 11, BLUE, bold=True)
    s.rect(560, 40, 26, 90, 'red', rx=3)
    s.text(592, 60, 'the arrow\'s head', 11, INK)
    s.path(f'M{hx},{hy} L{hx - 90},{hy + 45}', dashed=True)
    s.text(hx - 300, hy + 46, 'reflect(-dir, n): into the floor', 11, RED)
    s.rect(hx - 4, hy - 9, 8, 8, 'blue', rx=4)
    s.text(hx + 14, hy + 16, 'origin, 256 steps up', 10, BLUE)
    s.text(20, 290, 'reflect(d, n) = d - 2 dot(d, n) n: the part of d along the normal turned round, the rest kept.', 11, INK)
    return s.html()


def fresnel():
    """Steps 2 and 9: Schlick's Fresnel with F0 = 0.3, against the angle from the normal."""
    s = Svg(760, 280, 'l130-fresnel')
    s.text(20, 18, 'F = 0.3 + 0.7 (1 - cos theta)^5: how much of what the reflection ray sees shows', 12, INK, bold=True)
    x0, y0, w, h = 90, 230, 560, 180
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    s.line(x0, y0, x0, y0 - h, col=SOFT)
    for deg in (0, 30, 60, 90):
        x = x0 + deg / 90 * w
        s.line(x, y0, x, y0 + 5, col=SOFT)
        s.text(x, y0 + 18, f'{deg} degrees', 10, SOFT, 'middle')
    for f in (0.3, 0.5, 1.0):
        s.text(x0 - 6, y0 - f * h + 4, f'{f:g}', 10, SOFT, 'end')
        s.line(x0 - 3, y0 - f * h, x0, y0 - f * h, col=SOFT)
    pts = []
    for k in range(0, 91, 2):
        c = math.cos(math.radians(k))
        F = 0.3 + 0.7 * (1 - c) ** 5
        pts.append((x0 + k / 90 * w, y0 - F * h))
    s.path('M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts), arrow=False)
    s.line(x0, y0 - 0.3 * h, x0 + w, y0 - 0.3 * h, col=RED, dashed=True)
    s.text(x0 + w - 4, y0 - 0.3 * h - 8, 'a constant 0.3', 10, RED, 'end')
    s.text(x0 + 20, y0 - 0.3 * h - 30, 'looking down at the floor: about a third', 11, INK)
    s.text(x0 + 300, y0 - h + 14, 'grazing: towards all of it', 11, INK)
    s.text(20, 270, 'theta: between the floor\'s normal and the way back to the camera. Lesson 38\'s F used H; a mirror\'s H is n.', 11, INK)
    return s.html()


def bounces():
    """Steps 5 and 10: one camera ray, its mirror rays from ball to ball, and the levels of the recursion (a sketch)."""
    s = Svg(760, 330, 'l130-bounces')
    s.text(20, 18, 'one camera ray: each hit shader traces the next ray, one level deeper, until depth reaches --bounces', 12, INK, bold=True)
    fy = 270
    s.line(30, fy, 520, fy, col=INK)
    s.text(518, fy + 16, 'floor', 11, INK, 'end')
    for x, y, r, col, name in ((440, 190, 70, 'grey', 'chrome'), (322, 246, 32, 'amber', 'gold')):
        s.parts.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{COL[col][0]}" stroke="{COL[col][1]}" stroke-width="1.5"/>')
        s.text(x + (16 if name == 'chrome' else 0), y + 4, name, 11, INK, 'middle')
    s.rect(36, 58, 16, 16, 'grey', rx=8)
    s.text(30, 50, 'camera', 11, INK)
    pts = [(44, 66), (372, 170), (299, 224), (200, 270), (120, 160)]
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        s.arrow(x1, y1, x2, y2)
    for k, (x, y) in enumerate([(200, 106), (322, 186), (238, 260), (148, 222)]):
        s.parts.append(f'<circle cx="{x}" cy="{y}" r="9" fill="#FFFFFF" stroke="{BLUE}" stroke-width="1.2"/>')
        s.text(x, y + 4, str(k + 1), 10, BLUE, 'middle', bold=True)
    s.box(540, 34, 200, 92, ['the payload', 'colour: what the ray saw', 'depth: mirror rays before it', 'each hit: depth + 1, or stop'], 'blue', 11, bold_first=True)
    s.box(540, 140, 200, 120, ['the levels', '1: the camera\'s ray, depth 0', '2: chrome to gold, depth 1', '3: gold to floor, depth 2',
                               '4: floor to sky, depth 3'], 'grey', 11, bold_first=True)
    s.text(20, 300, 'A sketch, not to scale: each ray leaves its surface at the angle it arrived, mirrored about the normal.', 11, INK)
    s.text(20, 318, 'The pipeline is made for --bounces + 1 levels: deeper than that, the specification says the trace is undefined.', 11, INK)
    return s.html()


def table():
    """Step 11: App A's binding table, as the app logs it, and which record each instance's rays run."""
    s = Svg(760, 230, 'l130-table')
    s.text(20, 18, 'App A\'s binding table: 128 bytes on the course\'s GPU (handles of 32 bytes, regions on 32)', 12, INK, bold=True)
    cells = [(0, 'ray generation', 'camera.rgen', 'purple'), (32, 'miss 0', 'sky.rmiss', 'grey'),
             (64, 'hit record 0', 'floor.rchit', 'green'), (96, 'hit record 1', 'mirror.rchit', 'amber')]
    for off, name, shader, col in cells:
        x = 40 + off * 5
        s.box(x, 50, 156, 56, [name, shader], col, 11, bold_first=True)
        s.text(x, 124, f'byte {off}', 10, SOFT)
    s.box(40, 150, 300, 56, ['the floor\'s instance', 'binding table offset 0'], 'green', 11, bold_first=True)
    s.box(360, 150, 360, 56, ['the four balls\' instances', 'binding table offset 1'], 'amber', 11, bold_first=True)
    s.arrow(190, 148, 400, 108)
    s.arrow(540, 148, 560, 108)
    return s.html()


def records():
    """Steps 15 and 18: App B's hit region: Lesson 124's plan, a record per geometry and ray type, each with its data."""
    s = Svg(760, 300, 'l130-records')
    s.text(20, 18, 'App B\'s hit region: 10 records, 48 bytes apart: record = offset + geometry x 2 + ray type', 12, INK, bold=True)
    for k in range(10):
        x = 20 + k * 72
        if k < 8:
            g, r = divmod(k, 2)
            lines = [f'record {k}', f'strip {g}', 'camera' if r == 0 else 'lobe ray']
            col = 'green' if r == 0 else 'grey'
        else:
            lines = [f'record {k}', 'the bars', 'camera' if k == 8 else 'lobe ray']
            col = 'purple' if k == 8 else 'grey'
        s.box(x, 44, 66, 66, lines, col, 10, bold_first=True)
    s.text(20, 134, 'green: floor.rchit, with the strip\'s roughness and F0 after its handle; purple: neon.rchit; grey: seen.rchit', 11, INK)
    s.box(20, 160, 330, 56, ['the floor\'s instance: offset 0', '4 geometries x 2 ray types: records 0 to 7'], 'green', 11, bold_first=True)
    s.box(370, 160, 370, 56, ['the eight bars\' instances: offset 8, shared', '1 geometry x 2 ray types: records 8 and 9'], 'purple', 11, bold_first=True)
    s.box(20, 232, 720, 50, ['one record: the group\'s handle, 32 bytes; the strip\'s data, 8 bytes; 8 bytes to the stride of 48',
                            'camera rays: record offset 0, stride 2; lobe rays: record offset 1, stride 2'], 'blue', 11, bold_first=True)
    return s.html()


def lobe():
    """Step 19: the facet normals drawn near n, the camera's ray mirrored in each, and the lobe's width by the roughness."""
    s = Svg(760, 320, 'l130-lobe')
    s.text(20, 18, 'each lobe ray: a facet normal h drawn near n, then the camera\'s ray mirrored in it', 12, INK, bold=True)
    for cx, spread, title in ((200, 7, 'roughness 0.12: a narrow lobe'), (560, 20, 'roughness 0.55: a wide lobe')):
        y0 = 250
        s.line(cx - 160, y0, cx + 160, y0, col=INK)
        ang_in = math.radians(48)   # the camera's ray arrives 48 degrees from n
        s.arrow(cx - 150 * math.sin(ang_in), y0 - 150 * math.cos(ang_in), cx - 3, y0 - 3)
        s.text(cx - 150, y0 - 112, 'the camera\'s ray', 10, INK)
        s.arrow(cx, y0, cx, y0 - 120)
        s.text(cx + 5, y0 - 116, 'n', 11, INK)
        for k in (-1, 0, 1):
            a = math.radians(48 + 2 * k * spread)   # a facet tilted by spread turns the mirror ray by twice that
            x2, y2 = cx + 140 * math.sin(a), y0 - 140 * math.cos(a)
            if k:
                s.path(f'M{cx},{y0} L{x2:.1f},{y2:.1f}', dashed=True)
            else:
                s.arrow(cx, y0, x2, y2)
        s.text(cx, y0 + 24, title, 11, BLUE, 'middle', bold=True)
    s.text(20, 300, 'A sketch, not to scale. Solid: the mirror direction, h = n; dashed: h tilted either way, l turned by twice the tilt.', 11, INK)
    s.text(20, 316, 'weight of a ray = G F (v . h) / ((n . v)(n . h)): Lesson 39\'s BRDF times the cosine, over the chance of drawing it.', 11, INK)
    return s.html()
