"""Lesson 85's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l85-route')
    boxes = [(150, ['Steps 1 to 7', 'culling, measured'], 'purple'), (80, ['Step 8', 'the files'], 'grey'),
             (190, ['Steps 9 to 14', 'App A: an asteroid belt'], 'blue'),
             (190, ['Steps 15 to 19', 'App B: a forest and its map'], 'green'), (80, ['Step 20', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def frame():
    """Step 1: one frame's command buffer, every command in order."""
    return flow('l85-frame', [
        ('start', ['one command buffer, every frame']),
        ('do', ['the fill: the count set to 0'], 'amber'),
        ('do', ['a barrier: the fill\'s transfer write, then', 'the shader\'s storage read and write'], 'grey'),
        ('do', ['the dispatch, one invocation an object:', 'its test; kept, a slot from the count', 'and its command there']),
        ('do', ['a barrier: the shader\'s storage write,', 'then the draw\'s indirect read'], 'grey'),
        ('end', ['the rendering: one vkCmdDrawIndirectCount', 'draws as many commands as the count says']),
    ], main_w=330, side_w=200, size=12, total_w=600).html()


def tests():
    """Step 2: one object's circle against the region, and the three tests (renders/make.out 2-35)."""
    s = Svg(760, 300, 'l85-tests')
    X = lambda x: 210 + x * 200
    Y = lambda y: 160 + y * 200
    # the region grown by the radius, dashed, then the region
    s.rect(X(-0.65), Y(-0.65), 260, 260, 'grey', rx=0, dashed=True)
    s.rect(X(-0.5), Y(-0.5), 200, 200, 'blue', rx=0)
    s.text(X(0.0), Y(0.5) - 8, 'the region, -0.5 to 0.5', 11, INK, 'middle')
    s.text(X(0.0), Y(0.65) - 4, 'grown by the radius', 11, SOFT, 'middle')
    objects = [('A', 0.125, 0.125, 'green', None), ('B', -0.625, -0.125, 'green', (-0.5, -0.125)),
               ('C', 0.625, -0.625, 'red', (0.5, -0.5)), ('D', -0.875, 0.375, 'red', (-0.5, 0.375))]
    for name, x, y, col, near in objects:
        fill, stroke, ink = COL[col]
        s.parts.append(f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="30" fill="{fill}" fill-opacity="0.7" stroke="{stroke}" stroke-width="1.5"/>')
        s.parts.append(f'<circle cx="{X(x):.1f}" cy="{Y(y):.1f}" r="2.5" fill="{ink}"/>')
        s.text(X(x) - 4, Y(y) - 8, name, 12, ink, 'middle', bold=True)
        if near:
            s.line(X(x), Y(y), X(near[0]), Y(near[1]), dashed=True, col='#2D3748')
            s.parts.append(f'<circle cx="{X(near[0]):.1f}" cy="{Y(near[1]):.1f}" r="3" fill="#2D3748"/>')
    lines = [('nearest: the centre clamped into the region,', True), ('the dot on the region\'s edge', False),
             ('kept when the centre is no farther', True), ('than 0.15, the radius, from it', True),
             ('A, inside: kept by every test', False),
             ('B, across the edge: kept by the circle;', False), ('the centre is outside, so its test culls it', False),
             ('C, at a corner: the circle stops short,', False), ('culled; the grown region keeps it', False),
             ('D, far out: culled by every test', False), ('', False),
             ('kept: by the circle 32, by the centre 16,', False), ('by the centre in the grown region 36', False)]
    for k, (t, bold) in enumerate(lines):
        if t:
            s.text(430, 30 + k * 20, t, 12, INK, bold=bold)
    return s.html()


def planes():
    """Step 5: a camera's volume from above, its planes, and six spheres against them."""
    s = Svg(760, 330, 'l85-planes')
    ex, ey = 190, 300                       # the eye
    half = 0.52                             # tan of half the angle, as drawn
    near, far = 46, 250
    def at(d, side): return ex + side * d * half, ey - d
    lx, ly = at(far + 34, -1); rx, ry = at(far + 34, 1)
    # the volume, between the near and the far plane
    nl, nr, fl, fr = at(near, -1), at(near, 1), at(far, -1), at(far, 1)
    s.parts.append(f'<path d="M{nl[0]:.1f},{nl[1]} L{fl[0]:.1f},{fl[1]} L{fr[0]:.1f},{fr[1]} L{nr[0]:.1f},{nr[1]} z" fill="#BEE3F8" fill-opacity="0.55" stroke="none"/>')
    s.line(ex, ey, lx, ly, col=INK); s.line(ex, ey, rx, ry, col=INK)
    s.line(fl[0] - 26, fl[1], fr[0] + 26, fr[1], col=INK)
    s.line(nl[0] - 30, nl[1], nr[0] + 30, nr[1], dashed=True, col=INK)
    s.parts.append(f'<circle cx="{ex}" cy="{ey}" r="4" fill="{INK}"/>')
    s.text(ex + 10, ey + 14, 'the eye', 11, INK)
    s.text((fl[0] + fr[0]) / 2, fl[1] - 8, 'far: z <= w', 11, INK, 'middle')
    s.text(nr[0] + 34, nr[1] + 4, 'near: 0 <= z', 11, INK)
    s.text(lx - 6, ly - 6, 'left: -w <= x', 11, INK, 'middle')
    s.text(rx + 6, ry - 6, 'right: x <= w', 11, INK, 'middle')
    # spheres: name, distance ahead, sideways as a share of the half width there (+ an offset in pixels), radius, colour
    def sphere(name, d, share, r, col, dx=0.0):
        cx, cy = ex + share * d * half + dx, ey - d
        fill, stroke, ink = COL[col]
        s.parts.append(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="{r}" fill="{fill}" fill-opacity="0.85" stroke="{stroke}" stroke-width="1.5"/>')
        s.parts.append(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="2.2" fill="{ink}"/>')
        s.text(cx + 5, cy - 4, name, 12, ink, bold=True)
    sphere('A', 150, 0.15, 17, 'green')
    sphere('B', 170, -1.0, 17, 'green', -7)
    sphere('C', 120, 1.0, 14, 'red', 34)
    sphere('D', 262, 1.0, 17, 'green', 9)
    sphere('E', 26, 0.0, 9, 'amber', -3)
    sphere('F', -18, 0.9, 9, 'red', 60)
    lines = [('a plane: (a, b, c, d), with (a, b, c) of length 1', True),
             ('distance = a x + b y + c z + d: how far inside', False),
             ('culled when distance < -radius, for any plane', True), ('', False),
             ('A: inside every plane: kept', False),
             ('B: its centre is outside the left plane, by', False), ('less than its radius: kept', False),
             ('C: more than its radius outside the right: culled', False),
             ('D: outside the volume, at its corner, yet within', False), ('its radius of both planes: kept', False),
             ('E: nearer than the near plane: culled, unless depth', False), ('clamp draws it; then the near plane is not tested', False),
             ('F: behind the eye: outside the left or the right', False)]
    for k, (t, bold) in enumerate(lines):
        if t:
            s.text(400, 28 + k * 21, t, 12, INK, bold=bold)
    return s.html()


def invocation():
    """Step 12: one invocation of cull.comp."""
    return flow('l85-invocation', [
        ('start', ['one invocation: rock = gl_GlobalInvocationID.x']),
        ('if', ['rock >= 512', 'past the last rock?'], ['return'], 'grey', 'exit'),
        ('do', ['for each of the five planes:', 'distance = dot(normal, centre) + w']),
        ('if', ['distance < -radius', 'wholly outside this plane?'], ['return: culled,', 'nothing written'], 'red', 'exit'),
        ('do', ['slot = atomicAdd(count, 1)', 'the count before the add: a slot of its own'], 'amber'),
        ('end', ['commands[slot] = the mesh\'s place in the pool,', 'one instance, first instance: the rock']),
    ], main_w=380, side_w=170, size=12, total_w=640).html()


def frame_a():
    """Steps 6 and 13: App A's frame, in the order it is recorded."""
    return flow('l85-frame-a', [
        ('start', ['ExecuteIteration: one command buffer,', 'begun, recorded, ended, submitted once']),
        ('do', ['the fill: the count set to 0'], 'amber'),
        ('do', ['a barrier: the fill\'s write, then', 'the shader\'s storage read and write'], 'grey'),
        ('do', ['cull.comp, 8 groups of 64: each rock\'s sphere', 'against five planes; kept, a slot and a command']),
        ('do', ['a barrier: the shader\'s writes, then the draw\'s', 'indirect read and the tally\'s vertex shader'], 'grey'),
        ('do', ['the rendering, through 512 x 480: the planet,', 'by vkCmdDrawIndexed with first instance 512']),
        ('do', ['one vkCmdDrawIndexedIndirectCount:', 'as many commands as the count says, at most 512']),
        ('end', ['through the whole target: the tally,', 'a bar as long as the count (Step 14)']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def frame_b():
    """Steps 6 and 19: App B's frame, in the order it is recorded."""
    return flow('l85-frame-b', [
        ('start', ['ExecuteIteration: EndFrame first (the slots the last', 'frame gave back are free); then one command buffer']),
        ('do', ['the fill, a barrier, cull.comp: each tree\'s', 'sphere against six planes; a barrier'], 'amber'),
        ('do', ['rendering 1, the picture: colour and depth cleared;', 'the land, then the kept trees by one call']),
        ('do', ['rendering 2, the map: colour kept, depth cleared;', 'viewport 200 x 200 at (304, 8), camera straight down'], 'grey'),
        ('do', ['the ground: darker where a pixel\'s point', 'is outside any of the six planes']),
        ('do', ['all 512 trees, one draw: grey dots']),
        ('do', ['the kept trees again, by the same commands', 'and the same count: dots in their own colours']),
        ('end', ['after Submit: TurnSeason writes', 'the next season\'s materials'], 'grey'),
    ], main_w=440, side_w=0, size=12, total_w=600).html()


def slots():
    """Step 17: the table's 12 slots while each of three frames is drawn, the next season already written, as
    BindlessIndexAllocator hands the slots out (renders/slots.out)."""
    rows = [r.split() for r in Path(__file__).with_name('renders').joinpath('slots.out').read_text().splitlines()
            if r.startswith('frame ')]
    assert len(rows) == 3 and all(len(r) == 14 for r in rows), rows
    s = Svg(760, 268, 'l85-slots')
    s.text(20, 20, 'the table while each frame is being drawn, the next season\'s materials already written', 12, INK, bold=True)
    x0, y0, w, h = 96, 52, 55, 40
    for k in range(12):
        s.text(x0 + k * w + w / 2, y0 - 8, str(k), 11, SOFT, 'middle')
    for j, r in enumerate(rows):
        y = y0 + j * (h + 14)
        s.text(20, y + 16, f'frame {r[1]}', 12, INK, bold=True)
        s.text(20, y + 32, ['spring', 'summer', 'autumn'][j], 11, SOFT)
        for k, cell in enumerate(r[2:]):
            x = x0 + k * w
            if cell == '.':
                s.box(x, y, w - 4, h, ['free'], 'grey', 10)
            elif cell.startswith('('):
                s.box(x, y, w - 4, h, [cell.strip('()'), 'in use'], 'amber', 10, dashed=True)
            elif cell.startswith('+'):
                s.box(x, y, w - 4, h, [cell[1:], 'next'], 'purple', 10)
            else:
                s.box(x, y, w - 4, h, [cell], 'green' if cell == 'ground' else 'blue', 10)
    s.text(20, 232, 'amber, dashed: given back for the next season, but in use by the frame being drawn: the slot waits', 11, INK)
    s.text(20, 250, 'purple: the next season\'s, written into a slot no draw reads; grey: free; the rest stay as they are', 11, INK)
    return s.html()
