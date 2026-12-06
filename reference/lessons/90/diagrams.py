"""Lesson 90's figures."""
import math
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def _circle(s, x, y, r, col, dashed=False):
    fill, stroke, _ = COL[col]
    dash = ' stroke-dasharray="4 3"' if dashed else ''
    s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r:.1f}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"{dash}/>')


def _poly(s, points, col, opacity=1.0):
    fill, stroke, _ = COL[col]
    pts = ' '.join(f'{x:.1f},{y:.1f}' for x, y in points)
    s.parts.append(f'<polygon points="{pts}" fill="{fill}" fill-opacity="{opacity}" stroke="{stroke}" stroke-width="1.5"/>')


def _dot(s, x, y, col='#2D3748', r=3.0):
    s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="{col}"/>')


def route():
    s = Svg(760, 92, 'l90-route')
    boxes = [(160, ['Steps 1 to 3', 'task shaders, measured'], 'purple'), (130, ['Steps 4 to 6', 'two apps, their files'], 'grey'),
             (160, ['Steps 7 to 12', 'App A, the bunny'], 'blue'), (160, ['Steps 13 to 19', 'App B, the meadow'], 'green'),
             (80, ['Step 20', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def task():
    """Step 1: the task workgroup's order, in words."""
    return flow('l90-task', [
        ('start', ['one task workgroup of 16 invocations,', 'one a meshlet']),
        ('do', ['invocation 0 sets the count to 0;', 'a barrier']),
        ('do', ['each tests its meshlet\'s circle; a', 'meshlet kept takes a slot from the', 'count, and writes its number there']),
        ('do', ['a barrier: every meshlet kept', 'counted and written']),
        ('end', ['every invocation launches the count:', 'mesh workgroup k draws the meshlet', 'in slot k of the payload']),
    ], main_w=330, side_w=200, size=12, total_w=600).html()


def grid():
    """Step 2: the 4 x 4 meshlets, the region, the survivors and the slots (renders/make.out 4-12)."""
    s = Svg(760, 280, 'l90-grid')
    s.text(20, 18, 'sixteen meshlets, the region dashed; each survivor takes the next slot of the payload', 12, INK, bold=True)
    x0, y0, c = 20, 32, 56
    s.rect(x0 + c, y0 + c, 2 * c, 2 * c, 'amber', rx=0, dashed=True)
    for i in range(16):
        gx, gy = i % 4, i // 4
        kept = i in (5, 6, 9, 10)
        s.box(x0 + gx * c + 6, y0 + gy * c + 6, c - 12, c - 12, [str(i)], 'blue' if kept else 'grey', 12, bold_first=kept)
    s.text(290, 52, 'the payload after the task shader: a survivor a slot', 12, INK, bold=True)
    for k in range(4):
        s.box(290 + k * 80, 62, 72, 40, [f'slot {k}', 'a survivor'], 'blue', 11, bold_first=True)
    lines = ['mesh workgroup k draws the meshlet in slot k: 5, 6, 9, 10',
             'taking k itself as the meshlet: it draws 0, 1, 2, 3',
             'launching 16, not 4: slots 4 to 15 were never written,',
             'and those workgroups drew meshlet 0',
             'no barrier before the launch: the count read as 2, and',
             'only slots 0 and 1, meshlets 5 and 6, were drawn']
    for k, t in enumerate(lines):
        s.text(290, 132 + k * 20, t, 12, INK)
    return s.html()


def meshlets():
    """Step 4: one sphere's 24 x 12 squares, unrolled, cut into 6 x 3 blocks; and the map's rows."""
    s = Svg(760, 356, 'l90-meshlets')
    s.text(20, 18, 'one sphere, unrolled: 24 squares round, 12 from pole to pole, cut into 18 meshlets of 4 x 4', 12, INK, bold=True)
    x0, y0, q = 20, 34, 12
    for b in range(18):
        bx, by = b % 6, b // 6
        s.box(x0 + bx * 4 * q, y0 + by * 4 * q, 4 * q, 4 * q, [str(b)], 'blue' if by == 1 else 'purple', 12, rx=0)
    for i in range(13):
        s.line(x0, y0 + i * q, x0 + 24 * q, y0 + i * q, col='#A0AEC0') if i % 4 else None
    for j in range(25):
        s.line(x0 + j * q, y0, x0 + j * q, y0 + 12 * q, col='#A0AEC0') if j % 4 else None
    s.text(x0 + 24 * q + 14, y0 + 14, 'stack 0: the top pole. A square here is', 11, INK)
    s.text(x0 + 24 * q + 14, y0 + 28, 'one triangle: blocks 0 to 5 have 28', 11, INK)
    s.text(x0 + 24 * q + 14, y0 + 68, 'blocks 6 to 11: 32 triangles each', 11, INK)
    s.text(x0 + 24 * q + 14, y0 + 116, 'stack 12: the bottom pole.', 11, INK)
    s.text(x0 + 24 * q + 14, y0 + 130, 'Blocks 12 to 17 have 28', 11, INK)
    s.text(x0, y0 + 12 * q + 16, 'slice 0', 11, SOFT)
    s.text(x0 + 24 * q, y0 + 12 * q + 16, 'slice 24: slice 0 again', 11, SOFT, 'end')
    # the map
    y1 = 234
    s.text(20, y1 - 10, 'the map: meshlet m in column m % 32 of row m / 32; a row is one task workgroup', 12, INK, bold=True)
    names = ['body', 'haunch', 'head', 'snout', 'ear', 'ear', 'ear', 'ear', 'tail', 'paw', 'foot']
    cols = ['blue', 'green', 'amber', 'purple', 'red', 'blue', 'green', 'amber', 'purple', 'red', 'blue']
    cw, ch = 16, 13
    for m in range(224):
        r, c = divmod(m, 32)
        if m < 198:
            fill, stroke, _ = COL[cols[m // 18]]
        else:
            fill, stroke = '#FFFFFF', '#A0AEC0'
        s.parts.append(f'<rect x="{20 + c * cw}" y="{y1 + r * ch}" width="{cw - 2}" height="{ch - 2}" fill="{fill}" stroke="{stroke}" stroke-width="1"/>')
    for r in range(7):
        s.text(20 + 32 * cw + 8, y1 + r * ch + 10, f'workgroup {r}: meshlets {32 * r} to {32 * r + 31}', 11, INK)
    s.text(20, y1 + 7 * ch + 16, 'a colour a sphere (five colours, used in turn), 18 cells each: body, haunch, head, snout, four half ears, tail, paw, foot;', 11, INK)
    s.text(20, y1 + 7 * ch + 31, 'white: numbers 198 to 223, which are no meshlets', 11, INK)
    return s.html()


def sides():
    """Step 8: the view from above, two of its four sides, and three meshlets' spheres."""
    s = Svg(760, 250, 'l90-sides')
    s.text(20, 18, 'the view from above: a sphere is culled only when it is whole on the outer side of one side', 12, INK, bold=True)
    ex, ey = 250, 232
    lx, ly, rx, ry = 70, 42, 430, 42
    _poly(s, [(ex, ey), (lx, ly), (rx, ry)], 'grey', 0.6)
    s.text(ex, ey + 14, 'the camera', 11, INK, 'middle')
    s.text(250, 60, 'inside the view', 11, SOFT, 'middle')
    # three spheres against the right side
    def foot(px, py):   # signed distance to the right side (positive inside), and the nearest point on it
        dx, dy = rx - ex, ry - ey; L = math.hypot(dx, dy); nx, ny = -dy / L, dx / L   # normal pointing inside? check below
        d = (px - ex) * nx + (py - ey) * ny
        return d, (px - d * nx, py - d * ny)
    spheres = [((300, 120), 26, 'green', ['kept: its centre is inside'], 560, 80),
               ((380, 118), 26, 'amber', ['kept: its centre is outside,', 'but nearer than its radius'], 560, 122),
               ((470, 150), 26, 'red', ['culled: its centre is outside', 'by more than its radius'], 560, 180)]
    for (cx, cy), r, col, words, tx, ty in spheres:
        _circle(s, cx, cy, r, col)
        d, (fx, fy) = foot(cx, cy)
        s.line(cx, cy, fx, fy, dashed=True, col='#4A5568')
        _dot(s, cx, cy)
        for k, t in enumerate(words):
            s.text(tx, ty + 15 * k, t, 11, INK)
    s.text(438, 46, 'the right side', 11, INK)
    s.text(20, 38, 'the left side', 11, INK)
    s.text(20, 200, 'dashed: each centre\'s distance', 11, SOFT)
    s.text(20, 215, 'from the right side', 11, SOFT)
    return s.html()


def square():
    """Steps 9 and 11: one square's two triangles, their order, and the vertex two triangles share."""
    s = Svg(760, 262, 'l90-square')
    s.text(20, 18, 'a square of the block, seen from outside the sphere: two triangles, each counter-clockwise', 12, INK, bold=True)
    ax, ay, w = 60, 50, 130
    A, D, B, C = (ax, ay), (ax + w, ay), (ax, ay + w), (ax + w, ay + w)
    _poly(s, [A, B, D], 'blue', 0.8)
    _poly(s, [D, B, C], 'green', 0.8)
    for (px, py), name, dx, dy in ((A, 'a', -14, -6), (D, 'd', 8, -6), (B, 'b', -14, 16), (C, 'c', 8, 16)):
        _dot(s, px, py); s.text(px + dx, py + dy, name, 13, INK, bold=True)
    s.text(ax + 26, ay + 48, '(a, b, d)', 12, INK)
    s.text(ax + 62, ay + 104, '(d, b, c)', 12, INK)
    s.text(ax, ay + w + 40, 'a: top left; b: below a;', 11, INK)
    s.text(ax, ay + w + 55, 'd: right of a; c: below d', 11, INK)
    # the next square, sharing d
    bx = 330
    s.text(bx, 46, 'two squares side by side share two vertices', 12, INK, bold=True)
    w2 = 90; x1, y1 = bx, 78
    P = [(x1, y1), (x1 + w2, y1), (x1 + 2 * w2, y1), (x1, y1 + w2), (x1 + w2, y1 + w2), (x1 + 2 * w2, y1 + w2)]
    _poly(s, [P[0], P[3], P[1]], 'blue', 0.8); _poly(s, [P[1], P[3], P[4]], 'green', 0.8)
    _poly(s, [P[1], P[4], P[2]], 'amber', 0.8); _poly(s, [P[2], P[4], P[5]], 'purple', 0.8)
    for p in P: _dot(s, *p)
    _dot(s, P[1][0], P[1][1], '#C53030', 5)
    s.text(P[1][0], y1 - 6, 'first vertex of two triangles', 11, '#C53030', 'middle')
    lines = ['A flat output of the vertices gives a triangle its first',
             'vertex\'s value: the green triangle and the amber one both',
             'start at the red vertex, so they would get one colour.',
             'A per-primitive output is written once a triangle.']
    for k, t in enumerate(lines):
        s.text(bx, y1 + w2 + 26 + 16 * k, t, 11, INK)
    return s.html()


def setup_a():
    """Step 10: the order of App A's Setup, and why."""
    return flow('l90-setup', [
        ('start', ['Setup']),
        ('do', ['shaders: the task and the mesh shader', 'compiled, with no device yet']),
        ('do', ['device: the extension, its two features,', 'and maintenance4 if the SPIR-V needs it']),
        ('do', ['depth: an image of the target\'s size']),
        ('do', ['pipeline: the stages checked, then built', 'from the code already compiled']),
        ('do', ['launch: 7 task workgroups, spread', 'within the device\'s limits']),
        ('end', ['camera: the matrix and the count,', 'the push constants of every frame']),
    ], main_w=330, side_w=200, size=12, total_w=600).html()


def field():
    """Steps 4 and 15: the field from above, the view, and the levels of detail by distance."""
    s = Svg(760, 300, 'l90-field')
    s.text(20, 18, 'the meadow from above: the view, and each plot\'s level by its distance from the camera', 12, INK, bold=True)
    x0, y0, sc = 20, 30, 1.9   # metres to pixels: the field is 160 x 128 m
    s.rect(x0, y0, 160 * sc, 128 * sc, 'grey', rx=0)
    cx, cy = x0 + 80 * sc, y0 + 129 * sc
    half = math.radians(25)
    def wedge(r0, r1, col):
        pts = []
        for k in range(13):
            a = -half + 2 * half * k / 12
            pts.append((cx + r1 * sc * math.sin(a), cy - r1 * sc * math.cos(a)))
        for k in range(12, -1, -1):
            a = -half + 2 * half * k / 12
            pts.append((cx + r0 * sc * math.sin(a), cy - r0 * sc * math.cos(a)))
        _poly(s, pts, col, 0.9)
    wedge(56, 128 / math.cos(half) * 0.905, 'purple'); wedge(24, 56, 'blue'); wedge(8, 24, 'green'); wedge(0, 8, 'amber')
    _dot(s, cx, cy)
    s.text(cx + 8, cy + 12, 'the camera', 11, INK)
    s.text(x0 + 4, y0 + 14, 'north: row 0', 11, SOFT)
    s.text(x0 + 4, y0 + 128 * sc - 6, 'south: row 255', 11, SOFT)
    tx = x0 + 160 * sc + 16
    rows = [('amber', 'level 0, under 8 m:', '4 mesh workgroups, 64 blades of 3 pieces'),
            ('green', 'level 1, under 24 m:', '2 workgroups, 32 blades of 2 pieces'),
            ('blue', 'level 2, under 56 m:', '1 workgroup, 16 blades of 1 piece'),
            ('purple', 'level 3, beyond:', '1 workgroup, the ground alone'),
            ('grey', 'outside the view:', 'nothing launched')]
    for k, (col, a, b) in enumerate(rows):
        s.rect(tx, 44 + 46 * k, 18, 18, col, rx=2)
        s.text(tx + 28, 52 + 46 * k, a, 12, INK, bold=True)
        s.text(tx + 28, 68 + 46 * k, b, 11, INK)
    s.text(tx, 284, '320 x 256 plots of half a metre: 81 920', 11, INK)
    return s.html()


def launch():
    """Step 17: 81 920 task workgroups on two axes, and a workgroup's number from its place."""
    s = Svg(760, 210, 'l90-launch')
    s.text(20, 18, '81 920 task workgroups do not fit one axis of 65 535: SplitGroupCount makes two rows', 12, INK, bold=True)
    x0, w = 20, 520
    s.box(x0, 36, w, 40, ['row 0: workgroups (0, 0) to (40959, 0)', 'plots 0 to 40 959: the north half of the field'], 'blue', 11, bold_first=True)
    s.box(x0, 84, w, 40, ['row 1: workgroups (0, 1) to (40959, 1)', 'plots 40 960 to 81 919: the south half, the camera\'s'], 'green', 11, bold_first=True)
    s.text(x0 + w + 16, 60, 'x: 40 960 across', 11, INK)
    s.text(x0 + w + 16, 108, 'y: 2 rows', 11, INK)
    s.box(x0, 144, w, 30, ['plot = gl_WorkGroupID.x + gl_WorkGroupID.y x gl_NumWorkGroups.x'], 'amber', 11)
    s.text(x0, 196, 'with x alone, row 1 would make plots 0 to 40 959 a second time, and the grass at the camera\'s feet is never made', 11, INK)
    return s.html()


def blade():
    """Step 18: a blade at each level of detail: its pieces, vertices and triangles."""
    s = Svg(760, 270, 'l90-blade')
    s.text(20, 18, 'one blade at each level: fewer pieces and a wider root as the plot gets further away', 12, INK, bold=True)
    def draw(x0, pieces, widen, title, note):
        base, top, h = 230, 60, 170
        pts = []
        for k in range(pieces):
            t = k / pieces
            y = base - h * t; mid = x0 + 46 * t * t; hw = 13 * widen * (1 - 0.6 * t)
            pts.append(((mid - hw, y), (mid + hw, y)))
        tip = (x0 + 46, base - h)
        for k in range(pieces - 1):
            (l0, r0), (l1, r1) = pts[k], pts[k + 1]
            _poly(s, [l0, r0, l1], 'green', 0.9); _poly(s, [r0, r1, l1], 'blue', 0.9)
        _poly(s, [pts[-1][0], pts[-1][1], tip], 'amber', 0.9)
        n = 0
        for l, r in pts:
            _dot(s, *l); s.text(l[0] - 6, l[1] + 4, str(n), 10, INK, 'end'); n += 1
            _dot(s, *r); s.text(r[0] + 6, r[1] + 4, str(n), 10, INK); n += 1
        _dot(s, *tip); s.text(tip[0] + 6, tip[1] + 2, str(n), 10, INK)
        s.text(x0 - 40, 252, title, 12, INK, bold=True)
        s.text(x0 - 40, 266, note, 11, INK)
    draw(80, 3, 1.0, 'level 0: 3 pieces', '7 vertices, 5 triangles')
    draw(320, 2, 1.8, 'level 1: 2 pieces', '5 vertices, 3 triangles')
    draw(560, 1, 2.6, 'level 2: 1 piece', '3 vertices, 1 triangle')
    return s.html()


def uniform():
    """Step 14: what stands between the app's Scene and the two shaders, and what a frame does."""
    s = Svg(760, 190, 'l90-uniform')
    s.text(20, 18, 'made once in Setup, above; done every frame, below', 12, INK, bold=True)
    s.box(20, 34, 130, 44, ['the Scene, 96 bytes', 'a struct of the app'], 'grey', 11, bold_first=True)
    s.box(190, 34, 130, 44, ['a uniform buffer', 'host-visible'], 'blue', 11, bold_first=True)
    s.box(360, 34, 150, 44, ['the set, written once:', 'binding 0 is the buffer'], 'green', 11, bold_first=True)
    s.box(550, 34, 190, 44, ['set 0, binding 0, in the task', 'and in the mesh shader'], 'purple', 11, bold_first=True)
    s.arrow(150, 56, 189, 56); s.arrow(320, 56, 359, 56); s.arrow(510, 56, 549, 56)
    s.box(360, 92, 150, 34, ['a set layout: uniform', 'buffer, TASK and MESH'], 'amber', 11)
    s.arrow(435, 92, 435, 79)
    y = 150
    steps = [(150, ['time = frame x step'], 'grey'), (140, ['Write, then Flush'], 'blue'), (180, ['record: bind the set, draw'], 'green'),
             (90, ['Submit'], 'grey'), (160, ['the framework waits'], 'grey')]
    x = 20
    for k, (w, text, col) in enumerate(steps):
        if k:
            s.arrow(x - 9, y + 15, x - 1, y + 15)
        s.box(x, y, w - 10, 30, text, col, 11)
        x += w
    return s.html()
