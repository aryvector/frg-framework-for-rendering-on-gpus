"""Lesson 95's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l95-route')
    boxes = [(150, ['Steps 1 to 6', 'the buffer, measured'], 'purple'), (90, ['Step 7', 'the files'], 'grey'),
             (160, ['Steps 8 to 14', 'App A: the marbles'], 'blue'), (160, ['Steps 15 to 20', 'App B: the picker'], 'green'),
             (90, ['Step 21', 'run both'], 'grey')]
    x = 20
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 13, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 15
    return s.html()


def rebuild():
    """Steps 1 and 12: the rebuild of one pixel from its id. In words; drawn in the left 350 units of 600."""
    return flow('l95-rebuild', [
        ('start', ['pass 1, each pixel a triangle', 'covers: its number plus 1;', '0 where no triangle is']),
        ('do', ['pass 2, each pixel: the id', 'at its own texel; 0 is', 'nothing here: stop']),
        ('do', ['the triangle, the id less 1:', 'its three corners, from the', "scene's own buffers"]),
        ('do', ['each corner projected as', 'pass 1 did; where it landed', 'on the screen, in pixels']),
        ('do', ['the pixel\'s three weights', 'in that screen triangle']),
        ('do', ['each divided by its corner\'s w,', 'then all three by their sum:', 'the weights on the surface']),
        ('end', ['the weights times whatever the', 'corners carry: a position, a', 'normal, a texture coordinate']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def bits():
    """Steps 5, 11 and 18: what the 32 bits of an id hold in each app."""
    s = Svg(760, 190, 'l95-bits')
    s.text(20, 18, 'one id: 32 bits a pixel, R32_UINT', 12, INK, bold=True)
    s.text(20, 44, 'App A', 12, INK, bold=True)
    s.box(80, 28, 480, 30, ['the object: the upper 24 bits'], 'blue', 11)
    s.box(560, 28, 160, 30, ['the triangle: 8 bits'], 'green', 11)
    s.text(80, 74, 'the triangle is its number in the scene\'s index buffer, 0 to 211; then 1 is added to the whole number', 11, SOFT)
    s.text(20, 112, 'App B', 12, INK, bold=True)
    s.box(80, 96, 320, 30, ['the toy: the upper 16 bits'], 'blue', 11)
    s.box(400, 96, 320, 30, ['the triangle: the lower 16 bits'], 'green', 11)
    s.text(80, 142, 'the triangle is its number in its own draw, gl_PrimitiveID; then 1 is added to the whole number', 11, SOFT)
    s.text(20, 176, '0 is never written by a triangle: it is what the target is cleared to, nothing here', 11, INK)
    return s.html()


def meshlets():
    """Step 10: the scene's triangles, by object, cut into meshlets (answer/a/Source/Marbles.cpp, MakeScene)."""
    s = Svg(760, 200, 'l95-meshlets')
    s.text(20, 18, 'the index buffer: 212 triangles, two meshes', 12, INK, bold=True)
    s.box(20, 30, 60, 34, ['table', '0, 1'], 'amber', 11)
    s.box(80, 30, 660, 34, ['the sphere: triangles 2 to 211, 210 of them'], 'blue', 11)
    s.text(20, 92, 'the meshlets: runs of 32 triangles at most, each of one object', 12, INK, bold=True)
    s.box(20, 104, 60, 34, ['object 0', '2'], 'amber', 11)
    x = 100
    for k in range(6):
        s.box(x, 104, 92, 34, ['32'], 'blue', 11)
        x += 92
    s.box(x, 104, 68, 34, ['18'], 'blue', 11)
    s.text(100, 156, 'object 1, a marble: seven meshlets, 6 x 32 + 18 = 210; and the same seven runs for each of the other twelve', 11, SOFT)
    s.text(20, 186, '1 + 13 x 7 = 92 meshlets: 92 mesh workgroups, one launch', 11, INK)
    return s.html()


def frame_a():
    """Steps 9 and 11: App A's frame, one command buffer, in order (answer/a/Source/Marbles.cpp, ExecuteIteration)."""
    s = Svg(760, 330, 'l95-frame-a')
    s.text(20, 18, 'App A: one frame, one command buffer, top to bottom', 12, INK, bold=True)
    rows = [
        (['the ids to COLOR_ATTACHMENT_OPTIMAL, the depth target to DEPTH_ATTACHMENT_OPTIMAL'], 'grey'),
        (['the first pass: scene.mesh and vis.frag, 92 mesh workgroups', 'ids cleared to 0, depth to 1.0; each pixel gets an id'], 'blue'),
        (['the hand-over: the ids to SHADER_READ_ONLY_OPTIMAL, after the first pass\'s writes'], 'amber'),
        (['the frame\'s target to COLOR_ATTACHMENT_OPTIMAL'], 'grey'),
        (['the second pass: fullscreen.vert and resolve.frag, 3 vertices', 'every pixel rebuilt from its id'], 'green'),
        (['the target to its FinalLayout(); the command buffer ended and submitted, once'], 'grey'),
    ]
    y = 34
    for k, (text, col) in enumerate(rows):
        h = 46 if len(text) > 1 else 30
        s.box(20, y, 720, h, text, col, 11, bold_first=len(text) > 1)
        if k + 1 < len(rows):
            s.arrow(380, y + h + 2, 380, y + h + 12)
        y += h + 14
    return s.html()


def pick():
    """Step 19: App B's frames (answer/b/Source/Picker.cpp, ExecuteIteration and Pick)."""
    s = Svg(760, 250, 'l95-pick')
    s.text(20, 18, 'App B: the pick is one frame late', 12, INK, bold=True)
    for k, x in enumerate((20, 400)):
        s.text(x, 44, f'frame {k}', 12, INK, bold=True)
        s.box(x, 54, 340, 30, ['first pass: the ids of this frame'], 'blue', 11)
        s.box(x, 94, 340, 46, ['second pass: pushed the picked id',
                               '0, nothing yet' if k == 0 else 'frame 0\'s: toy 6, triangle 96'], 'green', 11, bold_first=True)
        s.box(x, 150, 340, 30, ['Submit'], 'grey', 11)
        s.box(x, 190, 340, 46, ['ReadBack of the ids, on the CPU:', 'the texel at the picked pixel'], 'amber', 11, bold_first=True)
        for ya, yb in ((84, 92), (140, 148), (180, 188)):
            s.arrow(x + 170, ya + 1, x + 170, yb)
    s.path('M360,213 L380,213 L380,117 L398,117')
    return s.html()


def tiles():
    """Step 20: the row of tiles, as the finished app draws it for the picked id 393313 (toy 6, triangle 96)."""
    s = Svg(760, 150, 'l95-tiles')
    s.text(20, 18, 'the tiles: 15 places, 18 pixels apart, from x = 16; each tile 14 x 14, at y 484 to 497', 12, INK, bold=True)
    toy, tri = 6, 96
    x0, step, w = 40, 46, 34
    for place in range(15):
        x = x0 + place * step
        if place in (1, 6):
            s.text(x + w / 2, 70, 'gap', 10, SOFT, 'middle')
            continue
        if place == 0: lit, label = True, 'picked?'
        elif place < 6: lit, label = bool(toy >> (5 - place) & 1), f'{1 << (5 - place)}'
        else: lit, label = bool(tri >> (14 - place) & 1), f'{1 << (14 - place)}'
        s.box(x, 48, w, 34, ['1' if lit else '0'], 'amber' if lit else 'grey', 12)
        s.text(x + w / 2, 98, label, 10, SOFT, 'middle')
    s.text(x0 + 2 * step, 122, 'the toy, 4 bits: 0110 is 6', 11, INK)
    s.text(x0 + 7 * step, 122, 'the triangle, 8 bits: 01100000 is 96', 11, INK)
    s.text(20, 142, 'under each tile, what its bit is worth; the highest bit first', 11, SOFT)
    return s.html()


def perspective():
    """Steps 2 and 10: halfway across the screen is not halfway along the floor."""
    s = Svg(760, 250, 'l95-perspective')
    s.text(20, 18, 'an example: an edge from near (w = 1) to far (w = 4), seen on the screen', 12, INK, bold=True)
    s.text(20, 36, 'round numbers for the picture; this lesson\'s floor runs from w = 1 to w = 5', 11, SOFT)
    # the screen segment, halfway marked
    x0, x1, y = 60, 700, 80
    s.line(x0, y, x1, y, col=INK)
    s.text(x0, y - 12, 'near end, w = 1', 11, INK)
    s.text(x1, y - 12, 'far end, w = 4', 11, INK, 'end')
    mx = (x0 + x1) / 2
    s.parts.append(f'<circle cx="{mx}" cy="{y}" r="5" fill="#C05621"/>')
    s.text(mx, y - 12, 'the screen\'s halfway point: weights 0.5 and 0.5', 11, INK, 'middle')
    # the floor segment, with where that pixel really is
    y2 = 170
    s.line(x0, y2, x1, y2, col=INK)
    s.text(x0, y2 + 22, 'on the floor: 0', 11, INK)
    s.text(x1, y2 + 22, '1', 11, INK, 'end')
    t = (0.5 / 4) / (0.5 / 1 + 0.5 / 4)   # 0.2
    fx = x0 + t * (x1 - x0)
    s.parts.append(f'<circle cx="{fx}" cy="{y2}" r="5" fill="#2F855A"/>')
    s.text(fx, y2 + 22, 'divided by w: 0.5 / 1 and 0.5 / 4, made to add to 1: 0.8 and 0.2', 11, INK, 'start')
    s.parts.append(f'<circle cx="{mx}" cy="{y2}" r="5" fill="none" stroke="#C05621" stroke-width="2"/>')
    s.text(mx + 8, y2 + 42, 'not corrected: halfway along the floor', 11, '#652B19')
    s.line(mx, y + 6, fx, y2 - 6, dashed=True, col='#2F855A')
    s.text(20, 236, 'the rasterizer does this for every value it interpolates; a rebuild from the id must do it by hand', 11, SOFT)
    return s.html()
