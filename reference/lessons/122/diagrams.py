"""Lesson 122's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l122-route')
    boxes = [(110, ['Steps 1 to 4', 'measured'], 'purple'), (130, ['Steps 5 and 6', 'two apps, mistakes'], 'purple'),
             (70, ['Step 7', 'the files'], 'grey'), (150, ['Steps 8 to 13', 'App A: a strand of DNA'], 'blue'),
             (150, ['Steps 14 to 20', 'App B: hills, clouds'], 'green'), (70, ['Step 21', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def boxes():
    """Steps 1 and 7: what traversal does with a box, and what the intersection shader decides for each ray that enters it."""
    s = Svg(760, 300, 'l122-boxes')
    s.text(20, 18, 'the bottom level holds a box; the intersection shader decides where, if anywhere, the shape inside is hit', 12, INK, bold=True)
    # One sphere in its box, seen from the side: the camera's rays come from the left.
    cx, cy, r = 250, 160, 70
    s.rect(cx - r, cy - r, 2 * r, 2 * r, 'grey', 0, dashed=True)
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="#BEE3F8" stroke="#2B6CB0" stroke-width="1.5"/>')
    s.text(cx + r + 6, cy - r + 12, 'the box', 10, SOFT)
    s.text(cx, cy + 4, 'the sphere', 11, INK, 'middle')
    # Ray A: above the box. Ray B: through a corner of the box, past the sphere. Ray C: through the sphere.
    s.arrow(40, 72, 420, 72)
    s.text(40, 64, 'A: enters no box: no shader runs', 10, INK)
    # B runs along x + y = 290: it crosses the box's corner, (190, 100), and passes the centre at 85, more than r.
    s.arrow(60, 230, 262, 28)
    s.text(40, 250, 'B: through a corner of the box, past the sphere', 10, INK)
    yc = cy + 20
    s.arrow(40, yc, 420, yc)
    s.text(330, yc - 8, 'C: through the sphere', 10, INK)
    dx = (r * r - 20 * 20) ** 0.5
    for x, name, side in ((cx - dx, 'near root', 'end'), (cx + dx, 'far root', 'start')):
        s.parts.append(f'<circle cx="{x:.1f}" cy="{yc}" r="4.5" fill="#C53030"/>')
        s.text(x + (-14 if side == 'end' else 14), yc + 18, name, 10, INK, side)
    s.text(40, 280, 'B: disc < 0, return: nothing reported. C: the near root reported, the normal written first.', 11, INK)
    # What runs, in order, for a ray that enters the box.
    s.box(470, 40, 270, 46, ['the ray enters the box', 'traversal runs the intersection shader'], 'grey', 11, bold_first=True)
    s.arrow(605, 88, 605, 104)
    s.box(470, 106, 270, 46, ['the shader solves the quadratic', 'writes the hit attribute: the normal'], 'green', 11, bold_first=True)
    s.arrow(605, 154, 605, 170)
    s.box(470, 172, 270, 46, ['reportIntersectionEXT(t, 0u)', 'a candidate at t, with the normal'], 'amber', 11, bold_first=True)
    s.arrow(605, 220, 605, 236)
    s.box(470, 238, 270, 46, ['the nearest kept: closest hit', 'reads the normal, lights the point'], 'blue', 11, bold_first=True)
    return s.html()


def roots():
    """Steps 2 and 3: the quadratic the given shader solves, and the normals at the two roots."""
    s = Svg(760, 250, 'l122-roots')
    s.text(20, 18, 'the ray o + t d meets the sphere where |o + t d| = r: a quadratic in t, two roots', 12, INK, bold=True)
    s.text(20, 52, 'o: the ray\'s origin less the centre, in object space', 11, INK)
    s.text(20, 76, 'a = d . d,  b = o . d,  c = o . o - r x r', 11, INK, bold=True)
    s.text(20, 100, 'disc = b x b - a x c: below 0, the ray passes the sphere by', 11, INK)
    s.text(20, 134, 't near = (-b - sqrt(disc)) / a', 11, INK, bold=True)
    s.text(20, 154, 'the surface the ray reaches first: what the camera sees', 11, SOFT)
    s.text(20, 182, 't far = (-b + sqrt(disc)) / a', 11, INK, bold=True)
    s.text(20, 202, 'the back of the sphere, behind the front', 11, SOFT)
    s.text(20, 234, 'normal = normalize(o + t d): the hit point less the centre, made one long', 11, INK)
    cx, cy, r = 600, 135, 80
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="#EDF2F7" stroke="#4A5568" stroke-width="1.5"/>')
    yc = cy + 30
    dx = (r * r - 30 * 30) ** 0.5
    s.arrow(450, yc, 740, yc)
    s.text(450, yc - 8, 'the ray', 10, SOFT)
    for x, col, name in ((cx - dx, '#2F855A', 'near'), (cx + dx, '#C53030', 'far')):
        s.parts.append(f'<circle cx="{x:.1f}" cy="{yc}" r="4.5" fill="{col}"/>')
        nx, ny = (x - cx) / r, (yc - cy) / r
        s.parts.append(f'<line x1="{x:.1f}" y1="{yc}" x2="{x + nx * 40:.1f}" y2="{yc + ny * 40:.1f}" stroke="{col}" stroke-width="2"/>')
        s.text(x + nx * 40, yc + ny * 40 + 16, f'{name}: its normal', 10, INK, 'middle')
    s.text(cx, cy - r - 10, 'the near normal faces the camera; the far one away', 10, SOFT, 'middle')
    return s.html()


def small():
    """Step 4: a box smaller than its sphere. The shader runs only for rays that enter the box, so the shape is clipped."""
    s = Svg(760, 230, 'l122-small')
    s.text(20, 18, 'a box at 60% of the radius: rays that miss the box never ask the shader, so the sphere is cut to the box', 12, INK, bold=True)
    for cx, k, label in ((150, 1.0, 'the box holds the sphere: all of it drawn'), (450, 0.6, 'the box at 60%: only what is seen through it')):
        cy, r = 125, 70
        h = r * k
        s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{r}" fill="{"#BEE3F8" if k == 1.0 else "#EDF2F7"}" stroke="#2B6CB0" stroke-width="1.5"/>')
        if k < 1.0:
            s.parts.append(f'<rect x="{cx - h}" y="{cy - h}" width="{2 * h}" height="{2 * h}" fill="#BEE3F8" stroke="#2B6CB0" stroke-width="1"/>')
        s.parts.append(f'<rect x="{cx - h}" y="{cy - h}" width="{2 * h}" height="{2 * h}" fill="none" stroke="#4A5568" stroke-width="1.2" stroke-dasharray="5 3"/>')
        s.text(cx, cy + r + 24, label, 11, INK, 'middle')
    s.text(560, 80, 'blue: drawn', 11, INK, bold=True)
    s.text(560, 100, 'grey: inside the sphere,', 11, INK)
    s.text(560, 118, 'outside the box: the sky', 11, INK)
    s.text(560, 152, 'measured: 672 sphere', 11, INK)
    s.text(560, 170, 'pixels, then 414', 11, INK)
    return s.html()


def space():
    """App A, Steps 9 and 10: the instance's transform, and what the intersection shader is handed in the helix's own space."""
    s = Svg(760, 250, 'l122-space')
    s.text(20, 18, 'the bottom level is in the helix\'s own space; the instance places it in the world', 12, INK, bold=True)
    s.box(20, 40, 330, 94, ['the world: the camera\'s ray', 'starts at the eye, its direction of length 1',
                            'the beads scaled by 0.8, turned -75 degrees', 'about z, moved to (0, -0.1, -6.2)'], 'blue', 11, bold_first=True)
    s.box(410, 40, 330, 94, ['the helix\'s own space: the shader\'s ray', 'gl_ObjectRayOriginEXT, gl_ObjectRayDirectionEXT:',
                             'the world\'s ray turned back and divided by 0.8,', 'so its direction is 1.25 long'], 'green', 11, bold_first=True)
    s.arrow(352, 87, 406, 87)
    s.text(379, 78, 'the transform', 9, SOFT, 'middle')
    s.text(379, 104, 'undone', 9, SOFT, 'middle')
    s.text(20, 160, 'the same t in both spaces: o + t d in the helix\'s space is the world\'s point at t, turned back', 11, INK)
    s.text(20, 182, 'so the quadratic keeps a = d . d (1.5625 here, not 1), and t goes to reportIntersectionEXT as it is', 11, INK)
    s.text(20, 210, 'the normal it writes is in the helix\'s space too: the closest hit turns it into the world,', 11, INK)
    s.text(20, 230, 'mat3(gl_ObjectToWorldEXT), and makes it of length 1 again (the scale shortened it to 0.8)', 11, INK)
    return s.html()


def march():
    """App B, Step 16: the ground's intersection shader marches inside its tile's box."""
    s = Svg(760, 280, 'l122-march')
    s.text(20, 18, 'inside one tile\'s box: steps of 0.4 x the height above the ground (drawn twice as long), then halving the last one', 12, INK, bold=True)
    x0, x1, ytop, ybot = 120, 640, 50, 240
    s.rect(x0, ytop, x1 - x0, ybot - ytop, 'grey', 0, dashed=True)
    s.text(x1 + 6, ytop + 12, 'the tile\'s box', 10, SOFT)
    import math
    def ground(x):
        return 190 - 28 * math.sin((x - x0) / 95.0) - 15 * math.sin((x - x0) / 41.0 + 1.0)
    pts = ' '.join(f'{x},{ground(x):.1f}' for x in range(x0, x1 + 1, 4))
    s.parts.append(f'<polyline points="{pts}" fill="none" stroke="#2F855A" stroke-width="2.5"/>')
    s.text(x0 + 6, ybot - 6, 'the ground: max(Height(x, z), kWater)', 10, INK)
    # The ray: enters the box's left side high, goes down to the right.
    ray = lambda x: 70 + (x - 40) * 0.30
    s.arrow(40, ray(40), 700, ray(700))
    s.text(40, ray(40) - 8, 'the ray', 10, SOFT)
    t, xs = x0, []
    while t < x1 and ray(t) < ground(t):
        xs.append(t)
        above = ground(t) - ray(t)
        t += max(0.4 * above * 2.0, 6)   # the picture's slope is gentle: steps drawn at twice the scale
    for k, x in enumerate(xs):
        s.parts.append(f'<circle cx="{x:.1f}" cy="{ray(x):.1f}" r="3.5" fill="#2B6CB0"/>')
    s.parts.append(f'<circle cx="{t:.1f}" cy="{ray(t):.1f}" r="4" fill="#C53030"/>')
    s.text(x0 + 4, ray(x0) - 12, 'enter', 10, INK)
    s.text(t + 10, ray(t) - 22, 'below the ground: halve back to it', 10, INK)
    s.text(20, 266, 'blue: each step above the ground, shorter as the ground comes near; red: the first point below it', 11, INK)
    return s.html()


def records():
    """App B, Step 19: which hit record a hit on each geometry takes, and what each group holds."""
    s = Svg(760, 250, 'l122-records')
    s.text(20, 18, 'one bottom level, two geometries of boxes: a hit on geometry k takes hit record k (record stride 1)', 12, INK, bold=True)
    s.box(20, 44, 220, 64, ['geometry 0: 120 tile boxes', 'VK_GEOMETRY_OPAQUE_BIT_KHR', 'no any hit ever runs'], 'green', 11, bold_first=True)
    s.box(20, 140, 220, 64, ['geometry 1: the cloud box', 'not opaque', 'every candidate to the any hit'], 'blue', 11, bold_first=True)
    s.box(290, 44, 150, 64, ['hit record 0', 'at the hit region\'s start'], 'grey', 11, bold_first=True)
    s.box(290, 140, 150, 64, ['hit record 1', 'one stride further'], 'grey', 11, bold_first=True)
    s.box(490, 44, 250, 64, ['group 2: the ground (3 from Step 20)', 'terrain.rint, then surface.rchit', 'reports hit kind 0'], 'green', 11, bold_first=True)
    s.box(490, 140, 250, 64, ['group 3: the clouds (4 from Step 20)', 'cloud.rint, surface.rchit, cloud.rahit', 'reports hit kind 1; the any hit cuts gaps'], 'blue', 11, bold_first=True)
    for y in (76, 172):
        s.arrow(242, y, 286, y)
        s.arrow(442, y, 486, y)
    s.text(20, 232, 'the record a hit takes: instance offset 0 + geometry index x the trace\'s record stride 1 + record offset 0', 11, INK)
    return s.html()
