"""Lesson 103's figures."""
from pathlib import Path
import struct
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
HERE = Path(__file__).parent
OUT = (HERE / 'renders' / 'make.out').read_text().splitlines()
_L = (HERE / 'renders' / 'coverage.txt').read_text().split('\n')
PICS = {_L[k * 33]: _L[k * 33 + 1:k * 33 + 33] for k in range(5)}


def tris():
    """triangles.bin's three triangles, from the copy in renders/ (the measurements read the same file)."""
    data = (HERE / 'renders' / 'triangles.bin').read_bytes()
    v = struct.unpack('18f', data)
    return [[(v[t * 6 + 2 * k], v[t * 6 + 2 * k + 1]) for k in range(3)] for t in range(3)]


def route():
    s = Svg(760, 92, 'l103-route')
    boxes = [(150, ['Steps 1 to 5', 'measured, two paths'], 'purple'), (80, ['Step 6', 'the files'], 'grey'),
             (190, ['Steps 7 to 12', 'App A: the voxeliser'], 'blue'), (180, ['Steps 13 to 17', 'App B: the slivers'], 'green'),
             (80, ['Step 18', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def grid(s, x0, y0, c, name, title, outline=True):
    pic = PICS[name]
    s.text(x0, y0 - 8, title, 11, INK, bold=True)
    fill, stroke, _ = COL['blue']
    for y in range(32):
        for x in range(32):
            on = pic[y][x] == '#'
            s.parts.append(f'<rect x="{x0 + x * c}" y="{y0 + y * c}" width="{c}" height="{c}" fill="{fill if on else "#FFFFFF"}" stroke="#E2E8F0" stroke-width="0.4"/>')
    if outline:
        for t in tris():
            pts = ' '.join(f'{x0 + px * c:.1f},{y0 + py * c:.1f}' for px, py in t)
            s.parts.append(f'<polygon points="{pts}" fill="none" stroke="#C53030" stroke-width="1.2"/>')
    return sum(row.count('#') for row in pic)


def pictures():
    """Steps 2 and 3: what the overlap test and the rasterizer cover (coverage.txt; counts as make.out 6 and 10)."""
    s = Svg(760, 330, 'l103-pictures')
    s.text(20, 18, 'the 32 x 32 grid, the three triangles outlined in red, the covered pixels in blue', 12, INK, bold=True)
    c = 7
    n1 = grid(s, 40, 52, c, 'separating axes', 'the separating axis test: 163 pixels')
    n2 = grid(s, 420, 52, c, 'rasterizer', 'the GPU\'s rasterizer: 83 pixels')
    assert n1 == 163 and 'all three 163' in OUT[5] and n2 == 83 and 'all three 83' in OUT[9]
    s.text(40, 300, 'Left: every pixel a triangle overlaps, the same 163 as clipping each triangle to each square.', 11, INK)
    s.text(40, 318, 'Right: every pixel whose centre a triangle covers. The spike is gone; 7 of the needle\'s 38 are left.', 11, INK)
    return s.html()


def mistakes():
    """Step 3: the two partial tests against the clipping (make.out 13-23)."""
    s = Svg(760, 346, 'l103-mistakes')
    s.text(20, 18, 'two shortcuts: in red, what each adds or misses against the clipping', 12, INK, bold=True)
    c = 7
    truth = PICS['clipping']
    for k, (name, title) in enumerate([('edges only', 'the edges only, no bounding box'), ('centre within half', 'the centre within half a pixel of each edge')]):
        x0, y0 = 40 + k * 380, 52
        pic = PICS[name]
        s.text(x0, y0 - 8, title, 11, INK, bold=True)
        wrong = 0
        for y in range(32):
            for x in range(32):
                a, b = pic[y][x] == '#', truth[y][x] == '#'
                fillc = COL['red'][1] if a != b else (COL['blue'][0] if a else '#FFFFFF')
                wrong += a != b
                s.parts.append(f'<rect x="{x0 + x * c}" y="{y0 + y * c}" width="{c}" height="{c}" fill="{fillc}" stroke="#E2E8F0" stroke-width="0.4"/>')
        for t in tris():
            pts = ' '.join(f'{x0 + px * c:.1f},{y0 + py * c:.1f}' for px, py in t)
            s.parts.append(f'<polygon points="{pts}" fill="none" stroke="#2D3748" stroke-width="1"/>')
        want = 19 if k == 0 else 14
        assert wrong == want, (name, wrong)
        s.text(x0, y0 + 32 * c + 20, f'{want} pixels {"too many" if k == 0 else "missed"}', 11, INK, bold=True)
    assert '19 extra' in OUT[15] and '9.22 from the spike' in OUT[16] and '14 missed' in OUT[22]
    s.text(40, 310, 'Left: past the corners, up to 9 pixels past, where each edge is passed by a different corner of the square.', 11, INK)
    s.text(40, 328, 'Right: along slanted edges, where an edge cuts a square\'s corner.', 11, INK)
    return s.html()


def _edges_pass(tri, lo, hi):
    """The edge tests as the shader does them: for each edge, the square's corner furthest inward, inside."""
    (ax, ay), (bx, by), (cx, cy) = tri
    w = 1 if (bx - ax) * (cy - ay) - (by - ay) * (cx - ax) > 0 else -1
    out = []
    for k in range(3):
        (x0, y0), (x1, y1) = tri[k], tri[(k + 1) % 3]
        n = (w * -(y1 - y0), w * (x1 - x0))
        q = (hi[0] if n[0] > 0 else lo[0], hi[1] if n[1] > 0 else lo[1])
        out.append(((q[0] - x0) * n[0] + (q[1] - y0) * n[1] > 0, q))
    return out


def _box_pass(tri, lo, hi):
    xs, ys = [p[0] for p in tri], [p[1] for p in tri]
    return not (max(xs) <= lo[0] or min(xs) >= hi[0] or max(ys) <= lo[1] or min(ys) >= hi[1])


def sat():
    """Step 1: two triangles near one pixel's square: one an edge separates, one only the bounding box separates."""
    s = Svg(760, 300, 'l103-sat')
    s.text(20, 18, 'apart exactly when one of five axes separates them: the square\'s two, and the three edges\' normals', 12, INK, bold=True)
    lo, hi = (2.0, 2.0), (3.0, 3.0)
    cases = [([(1.5, 4.8), (4.8, 4.8), (4.8, 1.5)], 'an edge separates them', 'its corner furthest inward is outside the long edge'),
             ([(3.2, 3.2), (5.0, 4.0), (4.0, 5.0)], 'only the box separates them', 'each edge: a corner on its inner side; none in the triangle')]
    k = 46
    for i, (tri, title, note) in enumerate(cases):
        ox, oy = 30 + i * 380, 20
        P = lambda x, y: (ox + (x - 1.0) * k, oy + (y - 1.0) * k)  # noqa: E731
        s.text(ox, 46, title, 11, INK, bold=True)
        sq = [P(lo[0], lo[1]), P(hi[0], lo[1]), P(hi[0], hi[1]), P(lo[0], hi[1])]
        s.parts.append('<polygon points="' + ' '.join(f'{x:.1f},{y:.1f}' for x, y in sq) + f'" fill="{COL["blue"][0]}" stroke="{COL["blue"][1]}" stroke-width="1.5"/>')
        s.parts.append('<polygon points="' + ' '.join(f'{P(*p)[0]:.1f},{P(*p)[1]:.1f}' for p in tri) + f'" fill="{COL["amber"][0]}" stroke="{COL["amber"][1]}" stroke-width="1.5"/>')
        edges = _edges_pass(tri, lo, hi)
        box = _box_pass(tri, lo, hi)
        if i == 0:
            failing = [q for ok, q in edges if not ok]
            assert box and len(failing) == 1, edges
            q = failing[0]
            s.parts.append(f'<circle cx="{P(*q)[0]:.1f}" cy="{P(*q)[1]:.1f}" r="4" fill="#C53030"/>')
        else:
            assert not box and all(e[0] for e in edges), edges
            for _, q in edges:
                s.parts.append(f'<circle cx="{P(*q)[0]:.1f}" cy="{P(*q)[1]:.1f}" r="4" fill="#2F855A"/>')
            bx = [P(min(p[0] for p in tri), min(p[1] for p in tri)), P(max(p[0] for p in tri), max(p[1] for p in tri))]
            s.parts.append(f'<rect x="{bx[0][0]:.1f}" y="{bx[0][1]:.1f}" width="{bx[1][0] - bx[0][0]:.1f}" height="{bx[1][1] - bx[0][1]:.1f}" fill="none" stroke="#C53030" stroke-width="1.2" stroke-dasharray="4 3"/>')
        s.text(ox, 252, note, 11, INK)
    s.text(30, 280, 'Red dot: the corner that fails an edge. Green dots: the corner each edge tests, each inside. Dashed: the triangle\'s box.', 11, SOFT)
    return s.html()


# ---- The two apps (20 November) -----------------------------------------------------------------------------------

def _overlaps(tri, lo, hi):
    """Step 8's test, as cells.frag writes it: the box, then each edge's inward normal; a touch is not an overlap."""
    return _box_pass(tri, lo, hi) and all(ok for ok, _ in _edges_pass(tri, lo, hi))


def _inside(tri, p):
    """p strictly inside tri, either winding."""
    w = [(b[0] - a[0]) * (p[1] - a[1]) - (b[1] - a[1]) * (p[0] - a[0]) for a, b in zip(tri, tri[1:] + tri[:1])]
    return all(v > 0 for v in w) or all(v < 0 for v in w)


def paths():
    """Step 4: which path an app takes."""
    return flow('l103-paths', [
        ('start', ['Setup: the device, the extension asked for', 'as optional']),
        ('if', ['the device has VK_EXT_conservative_rasterization', 'and --conservative is auto'],
         ["the GPU's own mode: the state", 'chained to the rasterization state,', 'each triangle drawn as it is'], 'green', 'exit'),
        ('end', ['emulated: each triangle drawn grown, and', "Step 1's test in the fragment shader"], 'blue'),
    ], main_w=380, side_w=300, size=13).html()


def grown():
    """Steps 4 and 8: a thin triangle, its grown box, the triangle drawn instead, and the cells each way keeps."""
    tri = [(1.4, 4.7), (8.3, 1.6), (8.6, 2.1)]
    xs, ys = [p[0] for p in tri], [p[1] for p in tri]
    lo = (min(xs) - 1, min(ys) - 1)
    size = (max(xs) + 1 - lo[0], max(ys) + 1 - lo[1])
    big = [lo, (lo[0] + 2 * size[0], lo[1]), (lo[0], lo[1] + 2 * size[1])]
    W, H, c, ox, oy = 11, 7, 40, 60, 40
    s = Svg(760, 400, 'l103-grown')
    s.text(20, 22, "one thin triangle on a grid of cells: what the ordinary rasterizer covers, and what the emulation keeps", 12, INK, bold=True)
    s.parts.append(f'<clipPath id="l103-grown-clip"><rect x="{ox}" y="{oy}" width="{W * c}" height="{H * c}"/></clipPath>')
    pts = ' '.join(f'{ox + x * c:.1f},{oy + y * c:.1f}' for x, y in big)
    s.parts.append(f'<polygon points="{pts}" fill="{COL["amber"][0]}" fill-opacity="0.55" stroke="{COL["amber"][1]}" stroke-width="1.2" clip-path="url(#l103-grown-clip)"/>')
    ordinary = kept = made = 0
    for y in range(H):
        for x in range(W):
            centre = (x + 0.5, y + 0.5)
            fragment = _inside(big, centre)
            over = _overlaps(tri, (x, y), (x + 1, y + 1))
            assert fragment or not over, (x, y)          # every cell the triangle overlaps gets a fragment
            made += fragment; kept += over
            if over:
                s.parts.append(f'<rect x="{ox + x * c + 3}" y="{oy + y * c + 3}" width="{c - 6}" height="{c - 6}" fill="{COL["blue"][0]}" stroke="{COL["blue"][1]}" stroke-width="1.2"/>')
            if _inside(tri, centre):
                ordinary += 1
                s.parts.append(f'<circle cx="{ox + (x + 0.5) * c}" cy="{oy + (y + 0.5) * c}" r="5" fill="#2D3748"/>')
            elif fragment:
                s.parts.append(f'<circle cx="{ox + (x + 0.5) * c}" cy="{oy + (y + 0.5) * c}" r="2.5" fill="{COL["amber"][1]}"/>')
    for x in range(W + 1):
        s.line(ox + x * c, oy, ox + x * c, oy + H * c, col='#CBD5E0')
    for y in range(H + 1):
        s.line(ox, oy + y * c, ox + W * c, oy + y * c, col='#CBD5E0')
    bx = [ox + lo[0] * c, oy + lo[1] * c, size[0] * c, size[1] * c]
    s.parts.append(f'<rect x="{bx[0]:.1f}" y="{bx[1]:.1f}" width="{bx[2]:.1f}" height="{bx[3]:.1f}" fill="none" stroke="#C53030" stroke-width="1.4" stroke-dasharray="5 3"/>')
    pts = ' '.join(f'{ox + x * c:.1f},{oy + y * c:.1f}' for x, y in tri)
    s.parts.append(f'<polygon points="{pts}" fill="#2D3748" fill-opacity="0.25" stroke="#2D3748" stroke-width="1.6"/>')
    assert (ordinary, kept, made) == (2, 14, 62), (ordinary, kept, made)
    lx = ox + W * c + 24
    s.text(lx, 70, 'the triangle', 12, INK, bold=True)
    a, b, cc = tri
    width = abs((b[0] - a[0]) * (cc[1] - a[1]) - (b[1] - a[1]) * (cc[0] - a[0])) / ((b[0] - a[0]) ** 2 + (b[1] - a[1]) ** 2) ** 0.5
    assert abs(width - 0.58) < 0.005 and abs(max(xs) - min(xs) - 7.2) < 1e-9
    s.text(lx, 88, '7.2 cells across, at most 0.58', 11, INK)
    s.text(lx, 104, 'of a cell wide', 11, INK)
    s.text(lx, 136, f'big dot: a centre it covers,', 11, INK)
    s.text(lx, 152, f'the ordinary rasterizer: {ordinary} cells', 11, INK)
    s.text(lx, 184, 'dashed red: its box, grown by', 11, INK)
    s.text(lx, 200, 'a cell on every side', 11, INK)
    s.text(lx, 232, 'amber: the triangle drawn instead,', 11, INK)
    s.text(lx, 248, 'twice the grown box: a fragment', 11, INK)
    s.text(lx, 264, f'at every small dot: {made} in view', 11, INK)
    s.text(lx, 296, f'blue: the {kept} cells the test keeps,', 11, INK)
    s.text(lx, 312, 'every cell the triangle overlaps', 11, INK)
    s.text(60, 352, "Every blue cell's centre is inside the amber triangle, so every one gets a fragment; the fragment", 11, INK)
    s.text(60, 370, "shader's test throws the rest away. With the GPU's own mode, the rasterizer does both.", 11, INK)
    return s.html()


def strip():
    """Step 9: six points of a strip, read as a strip and as a list (Lesson 22's PrimitiveVertices)."""
    n = 6
    pts = [(i // 2, i % 2) for i in range(n)]            # left side then right side, along the ribbon
    as_strip = [(i, i + 1 + i % 2, i + 2 - i % 2) for i in range(n - 2)]
    as_list = [(3 * i, 3 * i + 1, 3 * i + 2) for i in range(n // 3)]
    assert len(as_strip) == 4 and len(as_list) == 2
    s = Svg(760, 250, 'l103-strip')
    s.text(20, 22, 'six points of a wire, left and right in turn: as a strip, and as a list', 12, INK, bold=True)
    cols = ['blue', 'green', 'blue', 'green']
    for panel, (tris_, title) in enumerate([(as_strip, 'a strip: n - 2 = 4 triangles'), (as_list, 'a list: n / 3 = 2 triangles')]):
        ox, oy, k = 60 + panel * 380, 84, 100
        P = lambda i: (ox + pts[i][0] * k, oy + pts[i][1] * k)   # noqa: E731
        s.text(ox - 30, 46, title, 12, INK, bold=True)
        for t, tri in enumerate(tris_):
            poly = ' '.join(f'{P(i)[0]:.1f},{P(i)[1]:.1f}' for i in tri)
            col = COL[cols[t] if panel == 0 else 'amber']
            s.parts.append(f'<polygon points="{poly}" fill="{col[0]}" stroke="{col[1]}" stroke-width="1.5"/>')
            cx = sum(P(i)[0] for i in tri) / 3; cy = sum(P(i)[1] for i in tri) / 3
            s.text(cx, cy + 4, ' '.join(str(i) for i in tri), 11, INK, 'middle')
        for i in range(n):
            s.parts.append(f'<circle cx="{P(i)[0]}" cy="{P(i)[1]}" r="4" fill="#2D3748"/>')
            s.text(P(i)[0] + (0 if i % 2 else 0), P(i)[1] + (-10 if i % 2 == 0 else 22), f'point {i}', 11, INK, 'middle')
    s.text(30, 222, 'A strip: triangle t is points t, t + 1 and t + 2, the last two swapped when t is odd, so all four wind one way.', 11, INK)
    s.text(30, 240, 'Read three points at a time, the same six points make two triangles, with a gap between them.', 11, INK)
    return s.html()


def count_bytes():
    """Step 10: a cell's 32 bits, a byte a wire, and cell (32, 22)'s count."""
    s = Svg(760, 170, 'l103-bytes')
    s.text(20, 22, "a cell's count: 32 bits, one byte for each wire, each added to by imageAtomicAdd", 12, INK, bold=True)
    parts = [('bits 24 to 31', 'unused', 'grey', 0), ('bits 16 to 23', 'the blue wire', 'blue', 0),
             ('bits 8 to 15', 'the green wire', 'green', 2), ('bits 0 to 7', 'the red wire', 'red', 2)]
    x = 40
    for title, who, col, n in parts:
        s.box(x, 40, 160, 56, [title, who, f'cell (32, 22): {n}'], col, 11, bold_first=True)
        x += 172
    value = sum(n << (8 * (3 - i)) for i, (_, _, _, n) in enumerate(parts))
    assert value == 0x202 == 514
    s.text(40, 124, "A fragment of wire w adds 1 shifted left by 8 x w: its own byte, so wires that share a cell never mix.", 11, INK)
    s.text(40, 142, 'Cell (32, 22), two triangles of the red wire and two of the green: 2 + 2 x 256 = 514.', 11, INK)
    return s.html()


def shared():
    """Step 14: a sample on an edge two slivers share, with the corners as given, widened and narrowed."""
    s = Svg(760, 230, 'l103-shared')
    s.text(20, 22, 'a sample (the dot) on the edge two slivers share: who covers it', 12, INK, bold=True)
    hub, a, b, cc = (0.0, 0.0), (4.0, -1.5), (4.0, 0.0), (4.0, 1.5)
    sample = (2.0, 0.0)
    cases = [(0.0, 'as given: exactly one covers it'), (0.06, 'widened: both cover it'), (-0.06, 'narrowed: neither')]
    for k, (pad, title) in enumerate(cases):
        ox, oy, sc = 40 + k * 245, 120, 48
        one = [hub, (a[0], a[1] - pad), (b[0], b[1] + pad)]
        two = [hub, (b[0], b[1] - pad), (cc[0], cc[1] + pad)]
        cover = [_inside(one, sample), _inside(two, sample)]
        want = {0.0: [False, False], 0.06: [True, True], -0.06: [False, False]}[pad]
        assert cover == want, (pad, cover)
        for tri, col in ((one, 'blue'), (two, 'green')):
            poly = ' '.join(f'{ox + x * sc:.1f},{oy + y * sc:.1f}' for x, y in tri)
            s.parts.append(f'<polygon points="{poly}" fill="{COL[col][0]}" fill-opacity="0.8" stroke="{COL[col][1]}" stroke-width="1.4"/>')
        s.parts.append(f'<circle cx="{ox + sample[0] * sc}" cy="{oy + sample[1] * sc}" r="4.5" fill="#2D3748"/>')
        s.text(ox, 52, title, 11, INK, bold=True)
    s.text(30, 202, 'As given, the dot is on the edge of both; the rule gives it to exactly one (Lesson 25: the top-left rule, on', 11, INK)
    s.text(30, 220, 'the course\'s GPU). Widened, it is inside both: counted twice. Narrowed, inside neither: a gap.', 11, INK)
    return s.html()
