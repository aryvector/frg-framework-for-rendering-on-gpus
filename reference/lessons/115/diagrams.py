"""Lesson 115's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
MAT = ['#E63333', '#33CC33', '#3366E6', '#B2B2B2']
NAMES = ['red', 'green', 'blue', 'grey']
ROWS = [('glass', 3, 0x02), ('arrow, 225 degrees', 2, 0x01), ('arrow, 0 degrees', 0, 0x01), ('arrow, 90 degrees', 1, 0x01)]


def route():
    s = Svg(760, 92, 'l115-route')
    boxes = [(132, ['Steps 1 to 6', 'measured; two apps'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (218, ['Steps 8 to 14', 'App A: a chain of links'], 'blue'), (218, ['Steps 15 to 21', 'App B: a planet, a lamp'], 'green'),
             (66, ['Step 22', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def table():
    """Steps 1 and 2: each instance's position in the top level, its custom index, and the material each one picks."""
    s = Svg(760, 250, 'l115-table')
    s.text(20, 18, 'the top level as stored: the position is the order; the custom index is the number you chose', 12, INK, bold=True)
    cols = [(20, 'position'), (110, 'mesh'), (290, 'mask'), (370, 'custom index'), (500, 'material by custom'), (640, 'by position')]
    for x, t in cols:
        s.text(x, 48, t, 11, INK, bold=True)
    for k, (mesh, custom, mask) in enumerate(ROWS):
        y = 64 + k * 34
        s.text(20, y + 16, str(k), 11, INK)
        s.text(110, y + 16, mesh, 11, INK)
        s.text(290, y + 16, f'0x{mask:02X}', 11, INK)
        s.text(370, y + 16, str(custom), 11, INK)
        for x, m in ((500, custom), (640, k)):
            s.parts.append(f'<rect x="{x}" y="{y + 4}" width="18" height="16" fill="{MAT[m]}"/>')
            s.text(x + 26, y + 16, NAMES[m], 11, INK)
    s.text(20, 220, 'By position, the red arrow (position 2) is blue, the blue one (1) green, the green one (3) grey: measured, Step 2.', 11, INK)
    s.text(20, 238, 'Build the top level in another order and the positions change; the custom indices do not.', 11, SOFT)
    return s.html()


def masks():
    """Step 3: the cull mask against each instance's mask; hit only when they share a bit."""
    s = Svg(760, 246, 'l115-masks')
    s.text(20, 18, 'an instance can be hit only if cull mask & instance mask is not 0', 12, INK, bold=True)
    cases = [('rays 0x01, glass 0x02', 0x01, 0x02), ('rays 0x01, arrows 0x01', 0x01, 0x01), ('rays 0xFF, glass 0x02', 0xFF, 0x02),
             ('rays 0x01, glass 0x03', 0x01, 0x03)]
    for k, (title, cull, mask) in enumerate(cases):
        y = 40 + k * 44
        s.text(20, y + 22, title, 11, INK, bold=True)
        for b in range(8):
            bit = 7 - b
            for row, val in enumerate((cull, mask)):
                on = (val >> bit) & 1
                s.box(220 + b * 22, y + row * 18, 20, 16, [str(on)], 'blue' if on else 'grey', 9)
        both = cull & mask
        s.text(420, y + 22, f'& = 0x{both:02X}: {"can be hit" if both else "skipped"}', 11, INK, bold=True)
        s.text(600, y + 22, {0: 'the arrow seen', 1: 'the arrows hit'}.get(k, 'the glass hides the arrow'), 11, SOFT)
    s.text(20, 238, 'In each pair the top row is the ray\'s cull mask, the bottom the instance\'s mask, bit 7 on the left.', 11, SOFT)
    return s.html()


def sizes():
    """Step 4: bytes asked for, the same arrow 100 times, instanced and merged; and the same for a 3,000-triangle mesh."""
    s = Svg(760, 210, 'l115-sizes')
    s.text(20, 18, 'bytes the device asked for, 100 copies of one mesh: one BLAS and a TLAS of 100, against one merged BLAS', 12, INK, bold=True)

    def num(prefix):
        line = next(l for l in OUT if l.strip().startswith(prefix))
        a, b = line.split('instanced ')[1].split(', merged ')
        return int(a), int(b)
    rows = [('the arrow, 3 triangles', *num('100 arrows:')), ('a mesh of 3,000 triangles', *num('100 meshes of 3,000'))]
    for k, (title, inst, merged) in enumerate(rows):
        y = 44 + k * 74
        s.text(20, y + 12, title, 11, INK, bold=True)
        top = max(inst, merged)
        for j, (label, v, col) in enumerate((('instanced', inst, 'green'), ('merged', merged, 'amber'))):
            w = max(2, 440 * v / top)
            s.rect(200, y + j * 24, w, 18, col, 2)
            s.text(200 + w + 8 if w < 520 else 650, y + j * 24 + 13, f'{label}: {v:,}', 11, INK)
        s.text(20, y + 32, f'{merged / inst:.1f} times', 11, SOFT)
    s.text(20, 196, 'Instancing stores the mesh once; merging stores every copy. The bigger the mesh, the more it saves.', 11, INK)
    return s.html()


def build():
    """Step 11: what BuildStructure does with one geometry, in order, in words. Drawn in the left 350 units of 600, as
    Lesson 56's flowcharts are, so that a phone shows it whole."""
    return flow('l115-build', [
        ('start', ['BuildStructure(type, geometry, count)', 'one structure from one geometry']),
        ('do', ['ask the device for the sizes:', 'the build described, and its count;', 'no data is read yet']),
        ('do', ['a buffer of the structure\'s size,', 'for acceleration structure storage,', 'and the structure made on it']),
        ('do', ['scratch: its size plus the', 'alignment, a storage buffer;', 'its address rounded up']),
        ('do', ['record the build, then a barrier', 'from its writes to the later', 'builds\' and the shader\'s reads'], 'amber'),
        ('do', ['submit and wait: on return,', 'the structure is built']),
        ('end', ['its device address: what an', 'instance names its bottom', 'level by']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def levels():
    """Step 5: the two apps' structures: which bottom levels there are, and the records of each top level."""
    s = Svg(760, 300, 'l115-levels')
    s.text(20, 18, 'App A: one bottom level, twelve records', 12, INK, bold=True)
    s.box(20, 30, 150, 44, ['the link', '2,304 triangles'], 'blue', 11, bold_first=True)
    for k in range(12):
        x = 230 + k * 43
        s.box(x, 34, 38, 36, [str(k)], 'green' if k % 2 == 0 else 'purple', 11)
        s.line(170, 52, x, 52, dashed=True) if k == 0 else None
    s.text(230, 90, 'the top level: record i has the link\'s address, its place, and custom index i', 11, SOFT)
    s.text(230, 106, 'green: laid flat; purple: upright', 11, SOFT)
    s.text(20, 146, 'App B: two bottom levels, four records, in the order they are stored', 12, INK, bold=True)
    s.box(20, 160, 150, 44, ['the sphere', '3,968 triangles'], 'blue', 11, bold_first=True)
    s.box(20, 228, 150, 44, ['the square', '2 triangles'], 'amber', 11, bold_first=True)
    rows = [('0  the planet', 'material 1', 'mask 0x03', 'blue'), ('1  the lamp', 'material 3', 'mask 0x01', 'blue'),
            ('2  the floor', 'material 0', 'mask 0x03', 'amber'), ('3  the moon', 'material 2', 'mask 0x03', 'blue')]
    for k, (name, material, mask, col) in enumerate(rows):
        x = 230 + k * 130
        s.box(x, 172, 120, 78, [name, material, mask], col, 11, bold_first=True)
    s.line(170, 182, 230, 182, dashed=True)
    s.line(170, 250, 490, 250, dashed=True)
    s.text(230, 272, 'a record\'s colour is its mesh: three records name the sphere, one the square', 11, SOFT)
    s.text(230, 288, 'the material is the custom index; the stored position is only the order', 11, SOFT)
    return s.html()


def ray():
    """Step 9: a side view of the camera's view volume: under one pixel, the point of the near plane (depth 0) and of
    the far plane (depth 1), and the ray between them."""
    s = Svg(760, 274, 'l115-ray')
    ex, ey = 50, 120
    s.parts.append(f'<circle cx="{ex}" cy="{ey}" r="5" fill="#2D3748"/>')
    s.text(ex - 30, ey - 12, 'the eye', 11, INK)
    def at(x, f): return ey + (x - ex) * f
    nx, fx, edge = 260, 600, 0.18
    for f in (-edge, edge):
        s.line(ex, ey, fx + 60, at(fx + 60, f), dashed=True)
    s.line(nx, at(nx, -edge), nx, at(nx, edge), col='#2B6CB0')
    s.line(fx, at(fx, -edge), fx, at(fx, edge), col='#2B6CB0')
    s.text(nx - 6, at(nx, -edge) - 14, 'the near plane: depth 0', 11, '#2B6CB0', 'end')
    s.text(fx + 8, ey - 40, 'the far plane: depth 1', 11, '#2B6CB0')
    f = 0.08
    s.line(ex, ey, nx, at(nx, f), dashed=True)
    s.arrow(nx, at(nx, f), fx - 3, at(fx, f))
    for x in (nx, fx):
        s.parts.append(f'<circle cx="{x}" cy="{at(x, f):.1f}" r="4" fill="#C05621"/>')
    s.text(nx - 8, 180, 'clipToWorld x (x, y, 0, 1), over its w', 11, '#C05621', 'end')
    s.text(fx + 8, at(fx, f) + 4, 'clipToWorld x (x, y, 1, 1),', 11, '#C05621')
    s.text(fx + 8, at(fx, f) + 20, 'over its w', 11, '#C05621')
    cx, cy = 430, at(430, f)
    s.parts.append(f'<circle cx="{cx}" cy="{cy:.1f}" r="13" fill="none" stroke="#6B46C1" stroke-width="5"/>')
    s.text(cx, cy - 24, 'a link', 11, '#6B46C1', 'middle')
    s.text(20, 252, 'The ray is the part of the eye\'s line through this pixel that lies inside the view volume: t is 0 on the near plane.', 11, INK)
    s.text(20, 268, 'What is nearer than the near plane, or farther than the far plane, is not hit: a rasteriser would have clipped it.', 11, SOFT)
    return s.html()


def chain():
    """Step 12: the chain from above: the links' centres on a circle, link i at angle i twelfths of a turn; even links
    flat (a circle seen from above), odd links upright (seen edge on, along the chain)."""
    import math
    s = Svg(760, 370, 'l115-chain')
    cx, cy, rr = 200, 176, 105
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{rr}" fill="none" stroke="#A0AEC0" stroke-width="1" stroke-dasharray="3 3"/>')
    for i in range(12):
        a = 2 * math.pi * i / 12
        x, y = cx + rr * math.cos(a), cy + rr * math.sin(a)
        if i % 2 == 0:
            s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="34" fill="none" stroke="#2F855A" stroke-width="6" opacity="0.8"/>')
        else:
            tx, ty = -math.sin(a), math.cos(a)
            s.parts.append(f'<line x1="{x - 38 * tx:.1f}" y1="{y - 38 * ty:.1f}" x2="{x + 38 * tx:.1f}" y2="{y + 38 * ty:.1f}" '
                           f'stroke="#6B46C1" stroke-width="7" stroke-linecap="round" opacity="0.85"/>')
        lx, ly = cx + (rr + 52) * math.cos(a), cy + (rr + 52) * math.sin(a) + 4
        s.text(lx, ly, str(i), 11, INK, 'middle', bold=True)
    s.arrow(cx, cy, cx + 60, cy)
    s.text(cx + 30, cy - 6, 'x', 11, SOFT, 'middle')
    s.arrow(cx, cy, cx, cy + 46)
    s.text(cx - 10, cy + 40, 'z', 11, SOFT, 'middle')
    s.text(20, 360, 'Seen from above. Green: an even link, laid flat. Purple: an odd link, upright, seen edge on.', 11, INK)
    x0 = 400
    s.text(x0, 30, 'link i of 12: its place, read from the right', 12, INK, bold=True)
    s.box(x0, 46, 340, 50, ['3. moved to its centre:', '(r cos a, 0, r sin a), a = i / 12 of a turn'], 'blue', 11, bold_first=True)
    s.box(x0, 108, 340, 50, ['2. turned about y by 90 degrees - a:', 'an upright link\'s z axis now points outwards'], 'blue', 11, bold_first=True)
    s.box(x0, 170, 340, 50, ['1. an even link only: a quarter turn', 'about x, which lays it flat'], 'green', 11, bold_first=True)
    s.arrow(x0 + 170, 170, x0 + 170, 160)
    s.arrow(x0 + 170, 108, x0 + 170, 98)
    s.text(x0, 246, 'place = move x turn about y x quarter turn', 11, INK)
    s.text(x0, 264, 'The first matrix applied is the last one written.', 11, SOFT)
    s.text(x0, 290, 'r = 0.7 / (2 sin(180 degrees / 12)) = 1.35:', 11, INK)
    s.text(x0, 306, 'neighbouring centres are 0.7 apart.', 11, SOFT)
    return s.html()


def frame_a():
    """Step 13: App A's frame, in the order it is recorded: one command buffer, one Submit."""
    return flow('l115-frame-a', [
        ('start', ['ExecuteIteration: one command buffer', 'begun, recorded, ended, submitted once']),
        ('do', ['the camera: projection x view,', 'inverted, for the push constants']),
        ('do', ['the picture: UNDEFINED to GENERAL,', 'the layout a storage image is written in']),
        ('do', ['the pipeline, the set, the push constants;', 'the dispatch: 64 x 64 groups of 8 x 8']),
        ('do', ['the picture: GENERAL to TRANSFER_SRC_OPTIMAL;', 'this waits for the shader\'s writes'], 'amber'),
        ('do', ['the target: UNDEFINED to TRANSFER_DST_OPTIMAL;', 'the blit: the picture onto the target']),
        ('end', ['the target: TRANSFER_DST_OPTIMAL to', 'FinalLayout(); then Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def own():
    """Step 14: a link in its own space, cut through its axis: the tube's middle circle, a hit on the tube, the nearest
    point of the circle, and the normal from one to the other."""
    import math
    s = Svg(760, 250, 'l115-own')
    ox, oy, sc = 250, 120, 300
    s.line(ox - 220, oy, ox + 220, oy, dashed=True)
    s.arrow(ox, oy + 70, ox, oy - 88)
    s.text(ox + 8, oy - 80, 'z, the link\'s axis', 11, SOFT)
    s.text(ox + 196, oy + 16, 'x, y', 11, SOFT)
    for side in (-1, 1):
        cxx = ox + side * 0.5 * sc
        s.parts.append(f'<circle cx="{cxx}" cy="{oy}" r="{0.1 * sc}" fill="#E9D8FD" stroke="#6B46C1" stroke-width="1.5"/>')
        s.parts.append(f'<circle cx="{cxx}" cy="{oy}" r="3" fill="#2D3748"/>')
    cxx = ox + 0.5 * sc
    a = math.radians(-50)
    hx, hy = cxx + 0.1 * sc * math.cos(a), oy + 0.1 * sc * math.sin(a)
    s.parts.append(f'<circle cx="{hx:.1f}" cy="{hy:.1f}" r="4" fill="#C05621"/>')
    s.arrow(hx, hy, hx + 44 * math.cos(a), hy + 44 * math.sin(a))
    s.line(cxx, oy, hx, hy)
    s.text(hx + 50 * math.cos(a) + 6, hy + 44 * math.sin(a), 'the normal: hit - onRing', 11, '#C05621')
    s.text(hx + 10, hy + 6, 'the hit', 11, '#C05621')
    s.text(cxx - 4, oy + 46, 'onRing: 0.5 x normalize(hit.x, hit.y, 0)', 11, INK, 'middle')
    s.line(ox, oy + 62, cxx, oy + 62)
    s.text((ox + cxx) / 2, oy + 78, '0.5', 11, SOFT, 'middle')
    s.text(20, 218, 'A link cut through its axis, in its own space: the tube, twice, of radius 0.1 around the circle of radius 0.5.', 11, INK)
    s.text(20, 234, 'All twelve links are this one shape here. The normal is taken to the world by the instance\'s own matrix.', 11, SOFT)
    return s.html()


def pinhole():
    """Step 16: App B's camera: the eye, the three directions, and how a pixel's two numbers push the ray."""
    s = Svg(760, 240, 'l115-pinhole')
    ex, ey = 90, 150
    s.parts.append(f'<circle cx="{ex}" cy="{ey}" r="5" fill="#2D3748"/>')
    s.text(ex - 16, ey + 24, 'kEye', 11, INK, 'middle')
    s.arrow(ex, ey, 330, ey)
    s.text(336, ey + 4, 'forward, to kLookAt', 11, INK)
    px = 250
    s.line(px, 50, px, 250 - 20, col='#2B6CB0')
    s.text(px, 38, 'the picture, one unit ahead', 11, '#2B6CB0', 'middle')
    s.arrow(px, ey, px, 62)
    s.text(px - 8, 66, 'up x kTanHalf: the top row, y = -1', 11, '#2B6CB0', 'end')
    s.text(px + 8, 226, 'the bottom row, y = +1', 11, '#2B6CB0')
    ty = 96
    s.parts.append(f'<circle cx="{px}" cy="{ty}" r="4" fill="#C05621"/>')
    s.arrow(ex, ey, px + 150, ey + (ty - ey) * (px + 150 - ex) / (px - ex))
    s.text(px + 160, ey + (ty - ey) * (px + 150 - ex) / (px - ex) + 4, 'the pixel\'s ray', 11, '#C05621')
    s.text(480, 130, 'direction = forward', 11, INK)
    s.text(480, 148, '+ x times aspect times kTanHalf times right', 11, INK)
    s.text(480, 166, '- y times kTanHalf times up', 11, INK)
    s.text(480, 190, 'x and y: the pixel\'s centre, from -1 to 1.', 11, SOFT)
    s.text(480, 206, 'y is subtracted: rows run down, up runs up.', 11, SOFT)
    return s.html()


def rows():
    """Step 18: the four records as stored, and each one's mask against the two kinds of ray."""
    s = Svg(760, 250, 'l115-rows')
    cols = [(20, 'stored'), (80, 'instance'), (180, 'mesh'), (260, 'custom index'), (370, 'mask'),
            (440, 'the eye\'s rays, 0x01'), (600, 'rays to the lamp, 0x02')]
    for x, tx in cols:
        s.text(x, 22, tx, 11, INK, bold=True)
    data = [('the planet', 'sphere', 1, 0x03), ('the lamp', 'sphere', 3, 0x01), ('the floor', 'square', 0, 0x03),
            ('the moon', 'sphere', 2, 0x03)]
    for k, (name, mesh, material, mask) in enumerate(data):
        y = 36 + k * 40
        s.text(20, y + 22, str(k), 11, INK)
        s.text(80, y + 22, name, 11, INK)
        s.text(180, y + 22, mesh, 11, INK)
        s.text(260, y + 22, f'{material}: its material', 11, INK)
        s.text(370, y + 22, f'0x{mask:02X}', 11, INK)
        for x, cull, yes, no in ((440, 0x01, 'seen', 'not seen'), (600, 0x02, 'casts a shadow', 'passed through')):
            hit = cull & mask
            s.box(x, y + 4, 140, 28, [yes if hit else no], 'green' if hit else 'amber', 11)
    s.text(20, 214, 'A ray can hit an instance only if its cull mask and the instance\'s mask share a bit.', 11, INK)
    s.text(20, 232, 'The stored position, 0 to 3, is the instance id. The material is the custom index: 1, 3, 0, 2.', 11, SOFT)
    return s.html()


def edge():
    """Step 19: the last group of a row of App B's picture at 500 wide: columns 496 to 503, four with a pixel."""
    s = Svg(760, 150, 'l115-edge')
    cell, x0 = 60, 140
    for k in range(8):
        col = 496 + k
        inside = col < 500
        s.box(x0 + k * (cell + 4), 30, cell, 44, [str(col), 'traces' if inside else 'returns'], 'green' if inside else 'grey', 11,
              bold_first=True)
    s.text(20, 57, 'group 62:', 12, INK, bold=True)
    s.line(x0 + 4 * (cell + 4) - 2, 20, x0 + 4 * (cell + 4) - 2, 84, dashed=True)
    s.text(x0 + 4 * (cell + 4) + 4, 100, 'the picture ends here: width 500', 11, SOFT)
    s.text(20, 130, 'Groups 0 to 61 stop at column 495. The 63rd group, and the 38th row of groups, reach the edge.', 12, INK)
    return s.html()


def squares():
    """Step 20: where each kind of square is counted: the floor's in the world, a sphere's in its own space."""
    s = Svg(760, 200, 'l115-squares')
    s.box(20, 20, 350, 120, ['the floor: in the world', 'square = (floor(x), floor(z)) of the hit', 'one square a metre of the world,', 'however its record scales the mesh'], 'amber', 11, bold_first=True)
    s.box(390, 20, 350, 120, ['the planet, the moon: in their own space', 'a longitude, cut into 12, around own y', 'a latitude, cut into 6, from the pole', 'the squares lean and turn with the record'], 'blue', 11, bold_first=True)
    s.text(20, 164, 'first colour where the two numbers add up to an even number, second colour otherwise', 11, INK)
    s.text(20, 182, 'The shader never sees --tilt or --spin: the top level\'s transform took the ray into the planet\'s space.', 11, SOFT)
    return s.html()


def shadow():
    """Step 21: a side view: a point of the floor in the planet's shadow, a point in the light, and the lamp's sphere,
    which the rays towards the lamp pass through."""
    s = Svg(760, 260, 'l115-shadow')
    fy = 200
    s.line(40, fy, 720, fy, col='#2D3748')
    s.text(700, fy + 16, 'the floor', 11, SOFT, 'end')
    lx, ly = 600, 50
    s.parts.append(f'<circle cx="{lx}" cy="{ly}" r="24" fill="#FEEBC8" stroke="#C05621" stroke-width="1.5"/>')
    s.parts.append(f'<circle cx="{lx}" cy="{ly}" r="3" fill="#C05621"/>')
    s.text(lx + 30, ly - 8, 'the lamp: mask 0x01', 11, '#C05621')
    s.text(lx + 30, ly + 8, 'the light: its centre', 11, '#C05621')
    px, py = 330, 125
    s.parts.append(f'<circle cx="{px}" cy="{py}" r="52" fill="#BEE3F8" stroke="#2B6CB0" stroke-width="1.5"/>')
    s.text(px, py + 4, 'the planet: 0x03', 11, '#1A365D', 'middle')
    ax = 120
    hx = px - 52 * 0.82
    s.arrow(ax, fy - 3, 283, 147)
    s.parts.append(f'<circle cx="{ax}" cy="{fy}" r="4" fill="#2D3748"/>')
    s.text(ax - 6, fy + 18, 'in shadow: the ray hits the planet', 11, INK, 'middle') if False else s.text(40, fy + 18, 'in shadow: this ray hits the planet', 11, INK)
    bx = 520
    s.arrow(bx, fy - 3, lx - 2, ly + 5)
    s.parts.append(f'<circle cx="{bx}" cy="{fy}" r="4" fill="#2D3748"/>')
    s.text(bx - 60, fy + 18, 'lit: this ray enters the lamp\'s sphere,', 11, INK)
    s.text(bx - 60, fy + 34, 'which its cull mask, 0x02, skips', 11, INK)
    s.text(40, 250, 'Each ray starts 0.002 above the surface and goes no farther than the light.', 11, SOFT)
    return s.html()
