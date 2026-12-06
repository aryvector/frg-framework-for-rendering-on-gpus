"""Lesson 126's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l126-route')
    boxes = [(132, ['Steps 1 to 6', 'measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (218, ['Steps 8 to 14', 'App A: pebbles'], 'blue'), (218, ['Steps 15 to 20', 'App B: a lamp over hills'], 'green'),
             (66, ['Step 21', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def passes():
    """Steps 1, 8 and 9: what one invocation does for its pixel."""
    s = Svg(760, 200, 'l126-passes')
    s.text(20, 18, 'one invocation, one pixel: a camera query, then sixteen short ones from the point it found', 12, INK, bold=True)
    s.box(20, 44, 170, 64, ['the camera query', 'from (0, 0, 2) through', 'the pixel: the closest hit'], 'amber', 11, bold_first=True)
    s.arrow(192, 76, 214, 76)
    s.box(216, 44, 170, 64, ['what it hit', 't, the custom index,', 'the geometry index'], 'blue', 11, bold_first=True)
    s.arrow(388, 76, 410, 76)
    s.box(412, 44, 160, 64, ['sixteen queries', 'from eye + dir x t,', 'radius 0.3, first hit'], 'green', 11, bold_first=True)
    s.arrow(574, 76, 596, 76)
    s.box(598, 44, 142, 64, ['the colour', 'base x open / 16'], 'grey', 11, bold_first=True)
    s.text(20, 140, 'no hit: the sky, (0.39, 0.47, 0.67), and no occlusion rays', 11, INK)
    s.text(20, 162, 'the base: the floor grey, custom index 0; the head red, geometry 0 of index 1; the shaft yellow, geometry 1', 11, INK)
    s.text(20, 184, 'open: the rays that found nothing within the radius', 11, INK)
    return s.html()


def hemisphere():
    """Steps 1, 3 and 9: a point of the floor near the arrow, its sixteen rays within the radius, some blocked."""
    s = Svg(760, 240, 'l126-hemisphere')
    s.text(20, 18, 'a point of the floor: rays over the hemisphere, each only as long as the radius', 12, INK, bold=True)
    fy = 200
    s.line(40, fy, 720, fy, col='#4A5568')
    s.text(720, fy + 16, 'floor, z -0.6', 10, INK, 'end')
    ay = fy - 40
    s.parts.append(f'<line x1="312" y1="{ay}" x2="560" y2="{ay}" stroke="#C53030" stroke-width="6"/>')
    s.text(430, ay - 10, 'the arrow, 0.1 above', 10, INK, 'middle')
    cx, r = 250, 140
    s.parts.append(f'<path d="M {cx - r} {fy} A {r} {r} 0 0 1 {cx + r} {fy}" fill="none" stroke="#A0AEC0" stroke-dasharray="4 3"/>')
    s.text(cx - r + 4, fy - 6, 'radius 0.3', 10, SOFT)
    s.parts.append(f'<circle cx="{cx}" cy="{fy}" r="4" fill="#2D3748"/>')
    for k in range(8):
        a = math.radians(20 + k * 20.7)
        ex, ey = cx + r * math.cos(a), fy - r * math.sin(a)
        blocked = ex > 312 and ey < ay + 1 and math.cos(a) > 0
        if blocked:
            t = (fy - ay) / math.sin(a)
            bx, by = cx + t * math.cos(a), ay
            if 312 <= bx <= 560:
                s.parts.append(f'<line x1="{cx}" y1="{fy}" x2="{bx:.1f}" y2="{by:.1f}" stroke="#C53030" stroke-width="1.5"/>')
                continue
        s.parts.append(f'<line x1="{cx}" y1="{fy}" x2="{ex:.1f}" y2="{ey:.1f}" stroke="#2F855A" stroke-width="1.5"/>')
    s.text(500, 50, 'green: open, nothing within the radius', 11, INK)
    s.text(500, 70, 'red: blocked by the arrow', 11, INK)
    s.text(500, 98, 'ao = open / 16', 11, INK, bold=True)
    s.text(500, 118, 'open floor far away: 16 of 16', 11, INK)
    return s.html()


def tmin():
    """Step 3: an occlusion ray from the hit point with tmin 0 can hit the surface it starts on."""
    s = Svg(760, 180, 'l126-tmin')
    s.text(20, 18, 'tmin 0: the ray starts exactly on its own surface, and the triangle under it is a hit at t = 0', 12, INK, bold=True)
    s.line(60, 120, 700, 120, col='#4A5568')
    s.text(700, 136, 'the surface the camera ray hit', 10, INK, 'end')
    s.parts.append('<circle cx="220" cy="120" r="5" fill="#C53030"/>')
    s.arrow(220, 120, 360, 50)
    s.text(232, 150, 'eye + dir x t: on the surface, give or take a rounding', 10, INK)
    s.text(380, 54, 'tmin 0.001: hits closer than that are not hits', 11, INK, bold=True)
    s.text(380, 74, 'tmin 0: the start can be one, and a ray of open sky counts blocked', 11, INK)
    s.text(380, 94, 'Measured: speckles everywhere, the mean from 0.563 to 0.533', 11, INK)
    return s.html()


def directions():
    """Step 9: where ray i of sixteen points. A point of the unit square, stratified and rotated, then onto the disc,
    then up onto the hemisphere."""
    s = Svg(760, 292, 'l126-directions')
    s.text(20, 18, 'ray i of 16: a point of the unit square, then a point of the disc, then a direction', 12, INK, bold=True)
    # Panel 1: the unit square, sixteen columns, one point in each.
    x0, y0, side = 30, 50, 180
    s.rect(x0, y0, side, side, 'grey', rx=0)
    for k in range(1, 16):
        s.line(x0 + side * k / 16, y0, x0 + side * k / 16, y0 + side, col='#CBD5E0')
    def vdc(i):
        return int('{:032b}'.format(i)[::-1], 2) / 2 ** 32
    rot = (0.31, 0.62)
    for i in range(16):
        u = ((i + 0.5) / 16 + rot[0]) % 1.0, (vdc(i) + rot[1]) % 1.0
        cx, cy = x0 + side * u[0], y0 + side * (1 - u[1])
        s.parts.append(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="3.5" fill="#2F855A"/>')
    s.text(x0 + side / 2, y0 + side + 18, 'u.x: one column for each ray', 10, INK, 'middle')
    s.text(x0 + side / 2, y0 + side + 34, 'u.y: i, its bits reversed', 10, INK, 'middle')
    s.text(x0 + side / 2, y0 - 8, 'both moved by the pixel\'s rotation, wrapped', 10, INK, 'middle')
    s.arrow(222, 140, 262, 140)
    # Panel 2: the disc, r from u.x, the angle from u.y.
    cx, cy, R = 360, 140, 90
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{R}" fill="#EBF8FF" stroke="#3182CE" stroke-width="1.5"/>')
    for i in range(16):
        u = ((i + 0.5) / 16 + rot[0]) % 1.0, (vdc(i) + rot[1]) % 1.0
        r, phi = math.sqrt(u[0]), 2 * math.pi * u[1]
        s.parts.append(f'<circle cx="{cx + R * r * math.cos(phi):.1f}" cy="{cy - R * r * math.sin(phi):.1f}" r="3.5" fill="#2F855A"/>')
    s.text(cx, cy + R + 18, 'r: the square root of u.x', 10, INK, 'middle')
    s.text(cx, cy + R + 34, 'the angle: u.y of a whole turn', 10, INK, 'middle')
    s.text(cx, cy - R - 8, 'seen from above the point', 10, INK, 'middle')
    s.arrow(460, 140, 500, 140)
    # Panel 3: lifted onto the hemisphere: z the square root of 1 - u.x, so the length is 1.
    bx, by, H = 620, 230, 120
    s.line(bx - H - 10, by, bx + H + 10, by, col='#4A5568')
    s.parts.append(f'<path d="M {bx - H} {by} A {H} {H} 0 0 1 {bx + H} {by}" fill="none" stroke="#A0AEC0" stroke-dasharray="4 3"/>')
    for i in range(16):
        u = ((i + 0.5) / 16 + rot[0]) % 1.0, (vdc(i) + rot[1]) % 1.0
        r, phi = math.sqrt(u[0]), 2 * math.pi * u[1]
        x, z = r * math.cos(phi), math.sqrt(1 - u[0])
        s.parts.append(f'<line x1="{bx}" y1="{by}" x2="{bx + H * x:.1f}" y2="{by - H * z:.1f}" stroke="#2F855A" stroke-width="1.2"/>')
    s.parts.append(f'<circle cx="{bx}" cy="{by}" r="4" fill="#2D3748"/>')
    s.text(bx, by + 18, 'z: the square root of 1 - u.x', 10, INK, 'middle')
    s.text(bx, by + 34, 'more rays near the normal', 10, INK, 'middle')
    s.text(bx, 74, 'the floor, from the side', 10, INK, 'middle')
    return s.html()


def layers():
    """Steps 5 and 10: App A's ambient-occlusion buffer: one image of four layers, a 2D view of each for the shader
    that writes it, and the image's own view of all four for the shaders that read."""
    s = Svg(760, 250, 'l126-layers')
    s.text(20, 18, 'one image, R32_UINT, four array layers: frame f writes layer f % 4', 12, INK, bold=True)
    for k in range(4):
        x = 250 + k * 18
        y = 60 + k * 18
        s.rect(x, y, 150, 90, 'blue', rx=2)
        s.text(x + 146, y + 14, f'layer {k}', 10, INK, 'end')
    for k in range(4):
        y = 44 + k * 44
        s.box(20, y, 170, 34, [f'a 2D view of layer {k}', f'set {k}, binding 0: written'], 'green', 10, bold_first=True)
        s.arrow(192, y + 17, 250 + k * 18 - 2, 60 + k * 18 + 30)
    s.box(560, 80, 180, 60, ["the image's own view", 'a 2D array of all four', 'binding 2: read'], 'amber', 10, bold_first=True)
    s.arrow(558, 110, 456, 130)
    s.text(20, 226, 'ao.comp writes one layer through its 2D view (uimage2D); average.comp and clay.comp read', 11, INK)
    s.text(20, 242, 'every layer written so far through the array view (uimage2DArray): 16 rays a layer, 64 in all', 11, INK)
    return s.html()


def frame_a():
    """Steps 12 and 14: App A's frame, in the order it is recorded: one command buffer, one Submit."""
    return flow('l126-frame-a', [
        ('start', ['ExecuteIteration: frame f, one command buffer', 'layer f % 4, set f % 4, push (f, min(f + 1, 4))']),
        ('do', ['ao.comp: each pixel\'s count of open rays', 'into layer f % 4']),
        ('do', ['the total filled with 0; a barrier from the clear', 'to the reduction\'s reads and atomics'], 'amber'),
        ('do', ['a barrier: the layer\'s writes, then reads'], 'amber'),
        ('do', ['average.comp: every count added', 'into the total']),
        ('do', ['a barrier: the total\'s writes, then reads'], 'amber'),
        ('do', ['clay.comp: the picture from the layers', 'and the bar from the total']),
        ('end', ['the picture onto the target by a blit;', 'the target to FinalLayout(); Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def tree():
    """Step 14: one group of 16 x 16 adds its 256 numbers: 8 steps, strides 128 down to 1, a barrier after each."""
    s = Svg(760, 230, 'l126-tree')
    s.text(20, 18, 'a group of 256: entry i adds entry i + stride, for the entries below the stride; then barrier()', 12, INK, bold=True)
    rows = [(256, 'the counts written: barrier()'), (128, 'stride 128: barrier()'), (64, 'stride 64: barrier()'),
            (32, 'stride 32: barrier()'), (2, '...'), (1, 'stride 1: entry 0 holds the sum')]
    for k, (n, label) in enumerate(rows):
        y = 40 + k * 30
        w = 1.8 * n if n > 2 else 6 * n
        s.rect(20, y, max(w, 6), 18, 'blue' if k < 5 else 'green', rx=2)
        s.text(20 + max(w, 6) + 10, y + 13, f'{n} {"entries" if n > 1 else "entry"} hold a part: {label}', 10, INK)
    s.text(20, 222, 'invocation 0 then adds entry 0 to the total with atomicAdd: one atomic a group, 25 x 16 groups', 11, INK)
    return s.html()


def probes():
    """Steps 17 and 20: App B's texel, from the side: three rays straight down find the ground and its slope; one more
    goes towards the lamp, and a hill may be in its way."""
    s = Svg(760, 260, 'l126-probes')
    s.text(20, 18, 'one texel of the map, seen from the side: four ray queries', 12, INK, bold=True)
    pts = []
    for i in range(0, 721, 8):
        x = 20 + i
        u = (i - 470) / 70.0
        y = 220 - 120 * math.exp(-u * u) - 10 * math.sin(i / 60.0)
        pts.append((x, y))
    s.parts.append('<path d="M ' + ' L '.join(f'{x:.1f} {y:.1f}' for x, y in pts) + '" fill="none" stroke="#2F855A" stroke-width="2"/>')
    def ground(x):
        u = (x - 20 - 470) / 70.0
        return 220 - 120 * math.exp(-u * u) - 10 * math.sin((x - 20) / 60.0)
    for k, x in enumerate((150, 172)):
        s.arrow(x, 40, x, ground(x) - 3)
    s.text(150, 36, 'from y = 10, straight down', 10, INK, 'middle')
    gx, gy = 150, ground(150)
    s.parts.append(f'<circle cx="{gx}" cy="{gy:.1f}" r="4" fill="#2D3748"/>')
    s.text(gx - 6, gy + 20, 'the ground point: 10 less the distance', 10, INK, 'start')
    lx, ly = 330, 120
    s.parts.append(f'<circle cx="{lx}" cy="{ly}" r="7" fill="#F6E05E" stroke="#B7791F"/>')
    s.text(lx, ly - 14, 'the lamp', 10, INK, 'middle')
    s.arrow(gx + 4, gy - 2, lx - 8, ly + 3)
    s.text(232, 150, 'nothing between: lit', 10, INK, 'middle')
    hx = 560
    s.parts.append(f'<circle cx="{hx}" cy="{ground(hx):.1f}" r="4" fill="#2D3748"/>')
    s.line(hx, ground(hx), lx + 8, ly + 2, dashed=True, col='#C53030')
    s.text(740, 80, 'a hill in the way: in shadow', 10, INK, 'end')
    s.text(20, 252, 'a third ray down, one texel on in z, sits behind the second in this view: the three heights give the slope', 10, INK)
    return s.html()


def count():
    """Step 18: one subgroup of 8 lanes counts its lit texels: subgroupAdd, then one lane's atomicAdd."""
    s = Svg(760, 200, 'l126-count')
    s.text(20, 18, 'a subgroup (8 lanes on the course\'s GPU): one subgroupAdd, then one atomicAdd', 12, INK, bold=True)
    vals = [1, 1, 0, 1, 1, 1, 0, 0]
    for i, v in enumerate(vals):
        s.box(20 + i * 52, 40, 44, 34, [f'lane {i}', str(v)], 'green' if v else 'grey', 10, bold_first=True)
    s.arrow(230, 78, 230, 104)
    s.box(20, 106, 412, 30, ['subgroupAdd(seen): every lane holds 5'], 'blue', 11)
    s.arrow(230, 138, 230, 160)
    s.box(20, 162, 412, 30, ['if subgroupElect(): lane 0 alone, atomicAdd(total, 5)'], 'amber', 11)
    s.box(470, 106, 270, 86, ['a tile of 64 lit texels', 'one atomic a texel: 64', 'one atomic a subgroup: 8',
                              'every lane adding the sum: 8 x too much'], 'purple', 10, bold_first=True)
    return s.html()


def frame_b():
    """Step 19: App B's frame, in the order it is recorded."""
    return flow('l126-frame-b', [
        ('start', ['ExecuteIteration: one command buffer', 'push: the lamp (x, height, z), the texel\'s side']),
        ('do', ['the count filled with 0; a barrier from the clear', 'to the shader\'s reads and atomics'], 'amber'),
        ('do', ['the map: UNDEFINED to GENERAL;', 'visibility.comp over 53 x 32 groups of 8 x 8']),
        ('do', ['a barrier: the shader\'s writes, then', 'the bar\'s reads and writes'], 'amber'),
        ('do', ['bar.comp over the first 8 rows;', 'the host-read barrier for the count']),
        ('end', ['the map onto the target by a blit;', 'the target to FinalLayout(); Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()
