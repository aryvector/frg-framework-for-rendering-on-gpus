"""Lesson 120's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l120-route')
    boxes = [(132, ['Steps 1 to 6', 'measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (218, ['Steps 8 to 13', 'App A: stones at sundown'], 'blue'), (218, ['Steps 14 to 17', 'App B: two lenses'], 'green'),
             (66, ['Step 18', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def camera():
    """Steps 1 and 2: a 4 x 4 corner of the launch grid, each ray through its pixel's centre; launch y down, world y up."""
    s = Svg(760, 240, 'l120-camera')
    s.text(20, 18, 'the launch\'s top left 4 x 4 pixels: one ray through each pixel\'s centre, (id + 0.5) / size, y flipped', 12, INK, bold=True)
    x0, y0, c = 40, 50, 36
    for i in range(5):
        s.line(x0 + i * c, y0, x0 + i * c, y0 + 4 * c)
        s.line(x0, y0 + i * c, x0 + 4 * c, y0 + i * c)
    for yy in range(4):
        for xx in range(4):
            s.parts.append(f'<circle cx="{x0 + xx * c + c / 2}" cy="{y0 + yy * c + c / 2}" r="3" fill="#2F855A"/>')
            s.parts.append(f'<circle cx="{x0 + xx * c}" cy="{y0 + yy * c}" r="2.5" fill="#C53030"/>')
    s.text(x0, y0 + 4 * c + 18, 'green: the centres; red: the corners', 10, SOFT)
    s.text(40, 42, 'launch x, y: 0, 0 here', 10, SOFT)
    s.arrow(250, 60, 250, 200)
    s.text(258, 130, 'launch y: down', 11, INK, bold=True)
    s.arrow(400, 200, 400, 60)
    s.text(408, 130, 'world y: up', 11, INK, bold=True)
    s.text(500, 70, 'p = (id + 0.5) / size x 2 - 1', 11, INK, bold=True)
    s.text(500, 90, 'from -1 to 1 across the frame', 11, SOFT)
    s.text(500, 124, 'dir = (p.x k, -p.y k, -1)', 11, INK, bold=True)
    s.text(500, 144, 'k = tan(30 degrees): 60 degrees across', 11, SOFT)
    s.text(500, 164, 'the minus: row 0 is the top', 11, SOFT)
    s.text(20, 228, 'Measured: through the corners, 3,031 of 4,096 pixels changed; y not flipped, 4,090.', 11, INK)
    return s.html()


def _table(svg_id, cells, total, regions, last):
    s = Svg(760, 250, svg_id)
    s.text(20, 18, 'the binding table: a record a group; the records of a region are a stride apart', 12, INK, bold=True)
    scale = 3.2
    for off, size, name, col in cells:
        s.box(40 + off * scale, 50, size * scale - 4, 40, [name], col, 11)
        s.text(40 + off * scale, 106, str(off), 10, SOFT)
    s.text(40 + total * scale - 20, 106, str(total), 10, SOFT)
    s.text(40, 130, 'a region is {address, stride, size}; start is the table\'s first byte; bytes, on this GPU:', 11, SOFT)
    s.text(40, 150, regions, 11, INK)
    s.text(40, 176, 'traceRayEXT(..., missIndex, ...): the record at miss.deviceAddress + miss.stride x missIndex', 11, INK, bold=True)
    s.text(40, 198, 'missIndex 0, the camera\'s rays: the sky. ' + last[0], 11, INK)
    s.text(40, 220, last[1], 11, INK)
    return s.html()


def table():
    """Steps 4 and 13: the binding table's regions, the miss region of two records, and which record a miss index reads."""
    return _table('l120-table',
                  [(0, 32, 'ray gen', 'purple'), (32, 32, 'sky miss', 'green'), (64, 32, 'shadow miss', 'amber'), (96, 32, 'hit', 'blue')],
                  128, 'raygen = {start, 32, 32}; miss = {start + 32, 32, 64}; hit = {start + 96, 32, 32}',
                  ('missIndex 1, the shadow ray: the shadow miss.',
                   'Part 1\'s program and App A, from Step 13, lay their tables out the same way: four records, at these offsets.'))


def table3():
    """Step 11: App A's first binding table, three records, the miss region one record long."""
    return _table('l120-table3',
                  [(0, 32, 'ray gen', 'purple'), (32, 32, 'sky miss', 'green'), (64, 32, 'hit', 'blue')],
                  96, 'raygen = {start, 32, 32}; miss = {start + 32, 32, 32}; hit = {start + 64, 32, 32}',
                  ('No ray uses another index yet.',
                   'Step 13 adds the shadow miss as a second record of the miss region, and the hit record moves to 96.'))


def sky():
    """Step 5 and Step 10: what the sky's miss shader reads from the ray's direction: its height, and its angle to the sun."""
    import math
    s = Svg(760, 256, 'l120-sky')
    s.text(20, 18, 'the sky\'s miss shader: one direction, two questions', 12, INK, bold=True)
    cx, cy, r = 150, 200, 150
    s.parts.append(f'<path d="M {cx - r} {cy} A {r} {r} 0 0 1 {cx + r} {cy}" fill="none" stroke="{SOFT}" stroke-width="1.2"/>')
    s.line(cx - r - 10, cy, cx + r + 10, cy)
    s.text(cx + r + 14, cy + 4, 'horizon', 10, SOFT)
    a = math.radians(40)
    s.arrow(cx, cy, cx + r * math.cos(a), cy - r * math.sin(a))
    s.line(cx + r * math.cos(a), cy - r * math.sin(a), cx + r * math.cos(a), cy, dashed=True)
    s.text(cx + r * math.cos(a) + 6, cy - r * math.sin(a) / 2, 'y: how high', 11, INK, bold=True)
    s.text(10, 226, 'normalize(gl_WorldRayDirectionEXT): length 1,', 11, INK, bold=True)
    s.text(10, 242, 'so its y runs from 0 at the horizon to 1 straight up', 10, SOFT)
    x0 = 400
    s.text(x0, 50, 'up = sqrt(clamp(2.5 y, 0, 1))', 11, INK, bold=True)
    s.text(x0, 66, '0 at the horizon, 1 from y = 0.4 up', 10, SOFT)
    s.text(x0, 82, 'mix(kHorizon, kZenith, up): warm low, deep blue high', 10, SOFT)
    s.text(x0, 120, 'toSun = dot(direction, kSunDirection)', 11, INK, bold=True)
    s.text(x0, 136, 'the cosine of the angle between the two', 10, SOFT)
    s.text(x0, 152, 'more than cos(2.2 degrees) = 0.99926: the disc', 10, SOFT)
    s.text(x0, 168, 'otherwise the sky, plus the glow: 0.6 toSun^400', 10, SOFT)
    s.text(x0, 204, 'Both questions need length 1: Vulkan hands the miss shader', 11, INK)
    s.text(x0, 220, 'the direction the ray was traced with, as it was traced.', 11, INK)
    return s.html()


def lenses():
    """Step 5 and Steps 16 and 17: where a pixel's ray goes, through a pinhole and through an equidistant fisheye."""
    s = Svg(760, 260, 'l120-lenses')
    s.text(20, 18, 'one pixel, two lenses: q is the pixel\'s place in its view, -1 to 1', 12, INK, bold=True)
    # The pinhole: a flat screen one unit in front.
    s.box(20, 40, 340, 200, [], 'blue', 11)
    s.text(36, 62, 'pinhole', 12, INK, bold=True)
    s.line(60, 200, 320, 200)
    s.text(60, 216, 'the screen, 1 in front of the eye', 10, SOFT)
    s.arrow(190, 236, 190, 92)
    s.arrow(190, 236, 280, 100)
    s.text(196, 88, 'forward', 10, SOFT)
    s.text(36, 120, 'forward + q.x t right - q.y t up', 11, INK, bold=True)
    s.text(36, 136, 't = tan(half the angle of view)', 10, SOFT)
    s.text(36, 152, 'straight lines stay straight;', 10, SOFT)
    s.text(36, 168, 'never 90 degrees or more', 10, SOFT)
    # The fisheye: the angle grows with r.
    s.box(400, 40, 340, 200, [], 'green', 11)
    s.text(416, 62, 'equidistant fisheye', 12, INK, bold=True)
    s.parts.append(f'<circle cx="640" cy="150" r="70" fill="none" stroke="{SOFT}" stroke-width="1.2"/>')
    s.line(640, 150, 692, 103)
    s.text(668, 140, 'r', 11, INK, bold=True)
    s.text(416, 100, 'r = length(q); theta = r x half', 11, INK, bold=True)
    s.text(416, 116, 'the angle from the centre', 10, SOFT)
    s.text(416, 132, 'grows with r: 0 to half', 10, SOFT)
    s.text(416, 164, 'cos(theta) forward', 11, INK, bold=True)
    s.text(416, 180, '+ sin(theta) (q / r, in', 11, INK, bold=True)
    s.text(416, 196, 'right and up)', 11, INK, bold=True)
    s.text(416, 224, 'r > 1: outside the circle, no ray', 10, SOFT)
    return s.html()


def block():
    """Step 14: the camera block, as std140 lays it out and as the C++ struct must match it."""
    s = Svg(760, 250, 'l120-block')
    s.text(20, 18, 'the camera block, 64 bytes: each vec3 on a multiple of 16, the float after it in its last 4', 12, INK, bold=True)
    rows = [('eye', 'pinholeTan'), ('forward', 'fisheyeHalf'), ('right', 'unused'), ('up', 'unused')]
    for k, (v, f) in enumerate(rows):
        y = 34 + k * 40
        s.text(60, y + 22, str(16 * k), 10, SOFT, anchor='end')
        s.box(70, y, 300, 34, [v + ': vec3, bytes %d to %d' % (16 * k, 16 * k + 11)], 'blue', 11)
        s.box(374, y, 120, 34, [f], 'amber' if f != 'unused' else 'grey', 11)
    s.text(60, 34 + 4 * 40 + 6, '64', 10, SOFT, anchor='end')
    s.text(510, 60, 'A C++ struct of glm::vec3, float,', 11, INK)
    s.text(510, 76, 'glm::vec3, float, ... in this order', 11, INK)
    s.text(510, 92, 'has the same offsets: 0, 12, 16, 28 ...', 11, INK)
    s.text(510, 124, 'Four vec3s first and the floats', 11, INK)
    s.text(510, 140, 'after put forward at 12, where', 11, INK)
    s.text(510, 156, 'the shader reads it at 16.', 11, INK)
    s.text(20, 236, 'The block is written once, in Setup; the ray generation shader reads it at set 0, binding 2.', 11, INK)
    return s.html()
