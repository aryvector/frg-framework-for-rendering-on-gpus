#!/usr/bin/env python3
"""Diagrams for the early engine lessons (Parts 1 to 3), which had one picture each however long they were.

    python3 tools/diagrams/early_lessons.py      write each diagram into its lesson (between <!-- diagram:ID --> markers)

Each is inline SVG in the course's style: pastel fills, dark strokes, 11-13 px text. Box() refuses a label wider than
its box (at a conservative 7 px per character at 12 px), so a diagram cannot quietly overflow; tools/check_diagrams.py
checks the result on the page as well.
"""
import html, re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
FILL = {'red': '#FED7D7', 'green': '#C6F6D5', 'blue': '#BEE3F8', 'yellow': '#FEFCBF', 'purple': '#E9D8FD', 'grey': '#EDF2F7'}
INK = {'red': '#822727', 'green': '#22543D', 'blue': '#2A4365', 'yellow': '#744210', 'purple': '#44337A', 'grey': '#2D3748'}


def width_of(text, size): return len(text) * size * 0.58


TOO_WIDE = []


def Box(x, y, w, h, colour, *lines, size=12):
    out = [f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="4" fill="{FILL[colour]}" stroke="#2D3748" stroke-width="1.5"/>']
    top = y + h / 2 - (len(lines) - 1) * (size + 3) / 2 + size * 0.35
    for i, line in enumerate(lines):
        s = size if i == 0 else size - 1
        if width_of(line, s) > w - 8: TOO_WIDE.append(f'  {w:3} px box, needs {width_of(line, s) + 8:.0f}: "{line}"')
        out.append(f'<text x="{x + w / 2:.0f}" y="{top + i * (size + 3):.0f}" text-anchor="middle" font-size="{s}" fill="{INK[colour]}">{html.escape(line)}</text>')
    return '\n  '.join(out)


def Text(x, y, text, size=12, colour='#4A5568', anchor='start'):
    return f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-size="{size}" fill="{colour}">{html.escape(text)}</text>'


def Arrow(x1, y1, x2, y2, marker, colour='#4A5568'):
    return f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{colour}" stroke-width="1.6" marker-end="url(#{marker})"/>'


def Svg(ident, w, h, *parts):
    marker = f'ah-{ident}'
    defs = (f'<defs><marker id="{marker}" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto">'
            f'<path d="M0,0 L10,5 L0,10 z" fill="#4A5568"/></marker></defs>')
    body = '\n  '.join(p.replace('MARKER', marker) for p in parts)
    return (f'<!-- diagram:{ident} -->\n<svg viewBox="0 0 {w} {h}" xmlns="http://www.w3.org/2000/svg" style="max-width:100%;height:auto;margin:10px 0">\n  '
            f'{defs}\n  {body}\n</svg>\n<!-- /diagram:{ident} -->\n')


D = {}
D['l01-exits'] = ('01', 'sec0', Svg('l01-exits', 640, 175,
    Box(10, 67, 165, 40, 'blue', 'handle created', 'owned by a UniqueHandle'),
    Box(245, 15, 170, 32, 'grey', 'return: file missing'),
    Box(245, 71, 170, 32, 'grey', 'return: bad format'),
    Box(245, 127, 170, 32, 'grey', 'end of the function'),
    Box(490, 67, 140, 40, 'green', 'destructor runs', 'destroyed, once'),
    Arrow(175, 80, 242, 33, 'MARKER'), Arrow(175, 87, 242, 87, 'MARKER'), Arrow(175, 94, 242, 141, 'MARKER'),
    Arrow(415, 33, 487, 80, 'MARKER'), Arrow(415, 87, 487, 87, 'MARKER'), Arrow(415, 141, 487, 94, 'MARKER')))
D['l05-log'] = ('05', 'sec8', Svg('l05-log', 640, 175,
    Box(5, 60, 140, 50, 'blue', 'LogWarning()', '<< ... << End()'),
    Box(165, 60, 155, 50, 'purple', 'one record', 'level, category, where'),
    Box(340, 60, 150, 50, 'yellow', 'at or above', "the category's level?"),
    Box(507, 12, 128, 32, 'green', 'the console'),
    Box(507, 69, 128, 32, 'green', 'run.log'),
    Box(507, 126, 128, 32, 'green', 'MemorySink: tests', size=11),
    Arrow(145, 85, 162, 85, 'MARKER'), Arrow(320, 85, 337, 85, 'MARKER'),
    Arrow(490, 78, 504, 30, 'MARKER'), Arrow(490, 85, 504, 85, 'MARKER'), Arrow(490, 92, 504, 140, 'MARKER'),
    Text(415, 135, 'no: dropped, cheaply', 11, '#718096', 'middle'),
    Text(165, 40, 'the file and line are recorded without being told', 11, '#718096')))
D['l05-bug'] = ('05', 'assertions', Svg('l05-bug', 640, 150,
    Text(160, 18, 'a failure: it can happen', 13, '#2F855A', 'middle'),
    Text(480, 18, 'a bug: it must never happen', 13, '#C53030', 'middle'),
    Box(25, 30, 270, 44, 'green', 'a file missing', 'a GPU without ray tracing'),
    Box(345, 30, 270, 44, 'red', 'a null pointer where none is allowed', 'the same structure added twice'),
    Box(25, 96, 270, 44, 'green', 'returned as an Error', 'the caller decides: Lesson 10'),
    Box(345, 96, 270, 44, 'red', 'FRG_ASSERT: Critical at its line', 'then stop, before the damage travels'),
    Arrow(160, 74, 160, 93, 'MARKER'), Arrow(480, 74, 480, 93, 'MARKER')))
D['l06-chain'] = ('06', 'sec4', Svg('l06-chain', 640, 150,
    Box(5, 30, 170, 50, 'blue', 'VkDeviceCreateInfo', 'pNext'),
    Box(215, 30, 190, 50, 'purple', 'Vulkan13Features', 'pNext'),
    Box(445, 30, 190, 50, 'yellow', 'RayQueryFeaturesKHR', 'pNext = null'),
    Arrow(175, 55, 212, 55, 'MARKER'), Arrow(405, 55, 442, 55, 'MARKER'),
    Text(310, 110, 'Each structure names itself in sType; the driver follows pNext until it is null.', 12, '#4A5568', 'middle'),
    Text(310, 132, 'AddExtensionStruct(&yours) links yours in. The same sType twice is a bug: FRG_ASSERT.', 11, '#718096', 'middle')))
D['l10-chain'] = ('10', 'sec2', Svg('l10-chain', 640, 185,
    Box(10, 12, 220, 40, 'blue', 'InitRenderer', 'Context: "starting the renderer"'),
    Box(10, 72, 220, 40, 'blue', 'BuildMaterial', 'Context: "the lit material"'),
    Box(10, 132, 220, 40, 'red', 'LoadShaderCode', 'Error made: FileNotFound'),
    Arrow(120, 130, 120, 115, 'MARKER'), Arrow(120, 70, 120, 55, 'MARKER'),
    Text(260, 30, 'the error travels up; each caller adds what it was doing', 11, '#718096'),
    Box(260, 60, 370, 100, 'grey', 'the log reads outermost first:', 'starting the renderer  (Main.cpp:40)',
        '<- the lit material  (Material.cpp:12)', '<- FileNotFound: lit.frag  (Material.cpp:4)', size=12)))
D['l11-align'] = ('11', 'sec4', Svg('l11-align', 640, 150,
    Text(20, 22, 'one block; the next buffer needs an offset that is a multiple of 256', 12),
    Box(20, 40, 120, 40, 'blue', 'in use', '0 to 100'),
    Box(140, 40, 190, 40, 'grey', 'padding', '100 to 256: not free'),
    Box(330, 40, 180, 40, 'green', 'the new buffer', 'from 256'),
    Box(510, 40, 110, 40, 'yellow', 'free'),
    Text(20, 108, 'AlignUp(100, 256) = 256. The gap is part of the allocation, not free space:', 12),
    Text(20, 128, 'give it back to the free list and the next request lands on a misaligned offset.', 12, '#718096')))
D['l15-ring'] = ('15', 'sec4', Svg('l15-ring', 640, 160,
    Text(20, 20, 'one staging buffer, one slice per frame in flight', 12),
    Box(20, 32, 300, 44, 'red', 'slice 0: frame N', 'the GPU is still copying from it'),
    Box(320, 32, 300, 44, 'green', 'slice 1: frame N+1', 'Allocate() writes here'),
    Text(20, 104, "EndFrame() moves to the next slice. A slice is written again only after its frame's", 12),
    Text(20, 124, 'fence has signalled; before that, Allocate() returns nothing rather than overwrite.', 12),
    Text(20, 146, 'Full is an answer too: the caller waits, or uploads less this frame.', 11, '#718096')))
D['l20-stages'] = ('20', 'sec5', Svg('l20-stages', 640, 150,
    Box(5, 20, 140, 46, 'blue', 'the builder', 'Set... and Add...'),
    Box(170, 20, 140, 46, 'purple', 'Desc()', 'values only'),
    Box(335, 20, 150, 46, 'yellow', 'the assembly', 'pointers into itself'),
    Box(510, 20, 125, 46, 'green', 'vkCreate...', 'the pipeline'),
    Arrow(145, 43, 167, 43, 'MARKER'), Arrow(310, 43, 332, 43, 'MARKER'), Arrow(485, 43, 507, 43, 'MARKER'),
    Text(75, 90, 'you call it', 11, '#718096', 'middle'), Text(240, 90, 'copyable, testable', 11, '#718096', 'middle'),
    Text(410, 90, 'made last, never copied', 11, '#718096', 'middle'), Text(572, 90, 'assembly gone', 11, '#718096', 'middle'),
    Text(320, 128, 'Every pointer Vulkan reads is made in the last step, so none can outlive what it points at.', 12, '#4A5568', 'middle')))
slots = [Box(20 + i * 42, 90, 38, 30, 'green' if i == 5 else 'grey', str(n)) for i, n in enumerate(['0', '1', '2', '...', '16', '17', '18', '...'])]
D['l26-slots'] = ('26', 'sec8', Svg('l26-slots', 640, 170,
    Text(20, 20, 'one descriptor set', 12),
    Box(20, 32, 150, 34, 'blue', 'binding 0: camera'),
    Text(20, 84, 'binding 1: an array of 4096 textures', 12),
    *slots,
    Box(400, 34, 225, 50, 'purple', 'WriteImage(1, view, sampler,', 'layout, type, 17)'),
    Arrow(440, 84, 251, 88, 'MARKER'),                      # to slot 17's top edge, not over its number
    Text(20, 150, 'A write names the binding and the slot; slots never written stay empty, and are never read.', 12)))
D['l30-loop'] = ('30', 'sec3', Svg('l30-loop', 640, 170,
    Box(10, 30, 150, 50, 'blue', 'acquire', 'signals imageReady'),
    Box(240, 30, 160, 50, 'purple', 'submit the frame', 'waits imageReady'),
    Box(480, 30, 150, 50, 'green', 'present', 'waits renderDone'),
    Arrow(160, 55, 237, 55, 'MARKER'), Arrow(400, 55, 477, 55, 'MARKER'),
    Text(320, 98, 'the submit signals renderDone for present, and the fence for the CPU', 11, '#718096', 'middle'),
    '<path d="M555,80 C555,150 85,150 85,83" fill="none" stroke="#4A5568" stroke-width="1.6" marker-end="url(#MARKER)"/>',
    Text(320, 162, "the next frame: wait for this slot's fence before reusing its command buffer", 11, '#718096', 'middle')))
grid = []
for t in range(4):
    grid.append(Text(20, 58 + t * 30, f'thread {t}', 12))
    for f in range(2):
        grid.append(Box(110 + f * 130, 40 + t * 30, 120, 26, 'grey', 'its own pool'))
D['l46-grid'] = ('46', 'sec1', Svg('l46-grid', 640, 170,
    Text(170, 28, 'frame 0', 12, '#4A5568', 'middle'), Text(300, 28, 'frame 1', 12, '#4A5568', 'middle'),
    *grid,
    Text(380, 60, 'A pool is used by one thread at a time,', 11),
    Text(380, 80, 'and reset only when its frame is done:', 11),
    Text(380, 100, 'so every (thread, frame) pair gets one.', 11),
    Text(380, 130, '4 threads x 2 frames = 8 pools. Any', 11, '#718096'),
    Text(380, 148, 'layout works, if each pair has its own.', 11, '#718096')))


# ---- second batch: the shader lessons of Part 1, and 21, 40, 41, 50, 56 ----------------------------------------
def Line(x1, y1, x2, y2, colour='#4A5568', width=1.6, marker=True):
    return f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{colour}" stroke-width="{width}"' + (' marker-end="url(#MARKER)"/>' if marker else '/>')

# 02: coverage, computed - a pixel is shaded exactly when its centre is inside the triangle
tri = [(34, 146), (140, 18), (232, 128)]
def inside(px, py):
    (x1, y1), (x2, y2), (x3, y3) = tri
    d = lambda ax, ay, bx, by, cx, cy: (ax - cx) * (by - cy) - (bx - cx) * (ay - cy)
    a, b, c = d(px, py, x1, y1, x2, y2), d(px, py, x2, y2, x3, y3), d(px, py, x3, y3, x1, y1)
    return not ((a < 0 or b < 0 or c < 0) and (a > 0 or b > 0 or c > 0))
cells, covered = [], 0
for r in range(7):
    for c in range(11):
        x, y = 20 + c * 22, 10 + r * 22
        hit = inside(x + 11, y + 11); covered += hit
        cells.append(f'<rect x="{x}" y="{y}" width="22" height="22" fill="{FILL["green"] if hit else "#FFFFFF"}" stroke="#CBD5E0" stroke-width="1"/>')
D['l02-coverage'] = ('02', 'sec1', Svg('l02-coverage', 640, 175, *cells,
    '<polygon points="' + ' '.join(f'{x},{y}' for x, y in tri) + '" fill="none" stroke="#2B6CB0" stroke-width="2"/>',
    Text(275, 40, "Covered: the pixel's centre is inside.", 12),
    Text(275, 65, 'The fragment shader runs once per', 12),
    Text(275, 85, f'covered pixel: {covered} runs here, each with', 12),
    Text(275, 105, 'its own position and inputs.', 12),
    Text(275, 135, 'A pixel the edge only grazes gets nothing:', 11, '#718096'),
    Text(275, 153, 'its centre is outside, so no fragment.', 11, '#718096')))

D['l03-flow'] = ('03', 'sec2', Svg('l03-flow', 640, 185,
    Box(10, 15, 165, 38, 'red', 'vertex 0', 'outColour = red', size=12),
    Box(10, 66, 165, 38, 'green', 'vertex 1', 'outColour = green', size=12),
    Box(10, 117, 165, 38, 'blue', 'vertex 2', 'outColour = blue', size=12),
    Box(225, 55, 170, 60, 'yellow', 'the rasterizer', 'weights w0, w1, w2', 'for each pixel'),
    Box(445, 55, 185, 60, 'purple', 'the fragment', 'inColour =', 'w0 red + w1 green + w2 blue', size=12),
    Line(175, 34, 222, 72), Line(175, 85, 222, 85), Line(175, 136, 222, 98), Line(395, 85, 442, 85),
    Text(320, 178, 'location = 0 out, location = 0 in: matched by number, never by name', 11, '#718096', 'middle')))

import math
def ray(dx, dy, length=108):
    n = math.hypot(dx, dy); return 320 + dx / n * length, 150 + dy / n * length
L, V = (-0.6, -0.8), (0.95, -0.31)
H = (L[0] + V[0], L[1] + V[1])
(nx, ny), (lx, ly), (vx, vy), (hx, hy) = ray(0, -1), ray(*L), ray(*V), ray(*H)
D['l09-half'] = ('09', 'sec2', Svg('l09-half', 640, 175,
    '<line x1="60" y1="150" x2="580" y2="150" stroke="#2D3748" stroke-width="2"/>',
    Line(320, 150, nx, ny), Line(320, 150, lx, ly, '#DD6B20'), Line(320, 150, vx, vy, '#2B6CB0'), Line(320, 150, hx, hy, '#2F855A'),
    Text(nx - 6, ny - 6, 'N', 13, '#2D3748', 'end'), Text(lx - 6, ly, 'L: to the light', 12, '#C05621', 'end'),
    Text(vx + 6, vy, 'V: to the eye', 12, '#2B6CB0'), Text(hx + 6, hy - 4, 'H = normalise(L + V)', 12, '#2F855A'),
    Text(60, 170, 'Blinn-Phong: the highlight is brightest where H lines up with N, then pow(N·H, shininess)', 11, '#718096')))

lanes = []
rows = [('if (x < 4)', set(range(8))), ('then: a = f(x)', set(range(4))), ('else: a = g(x)', set(range(4, 8))), ('after the if', set(range(8)))]
for r, (label, active) in enumerate(rows):
    lanes.append(Text(20, 42 + r * 30, label, 12))
    for c in range(8):
        lanes.append(f'<rect x="{150 + c * 34}" y="{26 + r * 30}" width="30" height="24" rx="3" fill="{FILL["green"] if c in active else "#E2E8F0"}" stroke="#A0AEC0"/>')
lanes += [Text(150 + c * 34 + 15, 18, str(c), 11, '#718096', 'middle') for c in range(8)]
D['l12-divergence'] = ('12', 'sec4', Svg('l12-divergence', 640, 155, *lanes,
    Text(440, 60, 'The warp runs both sides.', 12), Text(440, 80, 'Grey lanes are masked off:', 12),
    Text(440, 100, 'they wait. The time is', 12), Text(440, 120, 'then + else, not either.', 12),
    Text(150, 150, '8 of a warp\'s 32 lanes shown', 11, '#718096')))

D['l13-hiding'] = ('13', 'sec3', Svg('l13-hiding', 640, 150,
    Text(10, 38, 'one wave', 12),
    Box(110, 20, 60, 28, 'green', 'math'), Box(170, 20, 300, 28, 'grey', 'waiting for memory: the ALU idles'), Box(470, 20, 60, 28, 'green', 'math'),
    Text(10, 98, 'ALU, 4 waves', 12),
    *[Box(110 + i * 60, 80, 60, 28, ['green', 'blue', 'purple', 'yellow'][i % 4], 'ABCD'[i % 4]) for i in range(8)],
    Text(110, 130, 'While A waits, B, C and D compute:', 11, '#718096'),
    Text(110, 146, "each wave's wait is another's turn. That is what occupancy buys.", 11, '#718096')))

D['l14-loop'] = ('14', 'sec16', Svg('l14-loop', 640, 150,
    Box(10, 25, 140, 46, 'blue', 'measure', 'timestamps, profiler'),
    Box(170, 25, 140, 46, 'purple', 'name it', 'which of the four?'),
    Box(330, 25, 140, 46, 'yellow', 'change one thing', 'the fix for that one'),
    Box(490, 25, 140, 46, 'green', 'measure again', 'did it move?'),
    Line(150, 48, 167, 48), Line(310, 48, 327, 48), Line(470, 48, 487, 48),
    '<path d="M560,71 C560,130 80,130 80,74" fill="none" stroke="#4A5568" stroke-width="1.6" marker-end="url(#MARKER)"/>',
    Text(320, 145, 'Two changes at once, and you will never know which one helped.', 11, '#718096', 'middle')))

D['l21-life'] = ('21', 'sec0', Svg('l21-life', 640, 150,
    Box(10, 30, 150, 50, 'grey', 'UNDEFINED', 'created: no contents'),
    Box(240, 30, 170, 50, 'yellow', 'TRANSFER_DST_OPTIMAL', 'the copy writes it', size=11),
    Box(490, 30, 140, 50, 'green', 'SHADER_READ_ONLY', 'sampled, every frame', size=11),
    Line(160, 55, 237, 55), Line(410, 55, 487, 55),
    Text(198, 48, 'barrier', 11, '#718096', 'middle'), Text(448, 48, 'barrier', 11, '#718096', 'middle'),
    Text(320, 115, 'A layout is how the bytes are arranged for the next use; a barrier is where it changes,', 12, '#4A5568', 'middle'),
    Text(320, 135, 'and says which earlier work must finish before the new use may begin.', 12, '#4A5568', 'middle')))

D['l40-time'] = ('40', 'sec0', Svg('l40-time', 640, 150,
    Box(10, 20, 110, 40, 'blue', 'SPIR-V'), Box(170, 20, 290, 40, 'red', "the driver compiles it to the GPU's own code", size=11),
    Box(510, 20, 120, 40, 'green', 'the pipeline'),
    Box(10, 90, 110, 40, 'blue', 'SPIR-V'), Box(170, 90, 290, 40, 'green', 'the cache has it: no compile', size=11),
    Box(510, 90, 120, 40, 'green', 'the pipeline'),
    Line(120, 40, 167, 40), Line(460, 40, 507, 40), Line(120, 110, 167, 110), Line(460, 110, 507, 110),
    Text(315, 78, 'first run: the slow part, once per pipeline', 11, '#718096', 'middle'), Text(315, 146, 'every run after: found by its key', 11, '#718096', 'middle')))

grid = []
for r in range(5):
    for c in range(8):
        grid.append(f'<rect x="{20 + c * 34}" y="{20 + r * 26}" width="34" height="26" fill="none" stroke="#A0AEC0"/>')
D['l41-grid'] = ('41', 'small teams of invocations', Svg('l41-grid', 640, 170,
    f'<rect x="20" y="20" width="255" height="117" fill="{FILL["blue"]}" stroke="#2B6CB0" stroke-width="2"/>', *grid,
    '<rect x="275" y="20" width="17" height="130" fill="#FED7D7" opacity="0.8"/>', '<rect x="20" y="137" width="272" height="13" fill="#FED7D7" opacity="0.8"/>',
    Text(305, 35, 'Blue: the image. Squares: workgroups,', 12),
    Text(305, 55, 'rounded up, so the last column and', 12),
    Text(305, 75, 'row hang over its edge. Their outside', 12),
    Text(305, 95, 'lanes (red) must do nothing:', 12),
    Text(305, 115, 'if (gid.x >= width || gid.y >= height) return;', 11, '#C53030'),
    Text(305, 140, '1920 x 1080 in 16 x 16 groups: 120 x 68 groups,', 11, '#718096'),
    Text(305, 157, '68 x 16 = 1088 rows, 8 past the bottom.', 11, '#718096')))

passes = ['shadow', 'gbuffer', 'lighting', 'bloom', 'compose']
bars = [('shadow map', 0, 2, 'blue'), ('G-buffer', 1, 2, 'purple'), ('lit colour', 2, 4, 'green'), ('bloom', 3, 4, 'purple')]
life = [Text(150 + i * 96, 18, p, 12, '#4A5568', 'middle') for i, p in enumerate(passes)]
for r, (name, a, b, colour) in enumerate(bars):
    life.append(Text(10, 44 + r * 26, name, 12))
    life.append(f'<rect x="{106 + a * 96}" y="{30 + r * 26}" width="{(b - a + 1) * 96 - 8}" height="20" rx="4" fill="{FILL[colour]}" stroke="#2D3748" stroke-width="1.2"/>')
D['l50-lifetimes'] = ('50', 'sec9', Svg('l50-lifetimes', 640, 170, *life,
    Text(10, 150, 'The G-buffer dies after lighting; bloom is born after it. Never alive at once: one piece of memory', 11, '#718096'),
    Text(10, 166, 'serves both (same colour). The graph finds this from what each pass reads and writes.', 11, '#718096')))

sizes = [('mip 0', '2048', 96), ('mip 1', '1024', 74), ('mip 2', '512', 57), ('mip 3', '256', 44), ('mip 4', '128', 34), ('mip 5', '64', 26)]
pyr, x = [], 15
for i, (m, t, w) in enumerate(sizes):
    pyr.append(f'<rect x="{x}" y="{110 - w}" width="{w}" height="{w}" fill="{FILL["green"] if i == 3 else "#E2E8F0"}" stroke="#2D3748" stroke-width="1.2"/>')
    pyr.append(Text(x + w / 2, 128, m, 11, '#4A5568', 'middle')); pyr.append(Text(x + w / 2, 143, t, 11, '#718096', 'middle'))
    x += w + 14
D['l56-mip'] = ('56', 'sec10', Svg('l56-mip', 640, 160, *pyr,
    Text(440, 40, 'Drawn 180 pixels wide:', 12), Text(440, 60, 'mip 3 (256) is the', 12),
    Text(440, 80, 'smallest that covers it.', 12),
    Text(440, 110, 'Mips 0 to 2 would be', 11, '#718096'), Text(440, 128, 'streamed, never seen.', 11, '#718096')))


def insert(lesson, section, block, ident):
    f = sorted((ROOT / 'lessons').glob(f'{lesson}-*.html'))[0]; s = f.read_text()
    s = re.sub(rf'<!-- diagram:{re.escape(ident)} -->.*?<!-- /diagram:{re.escape(ident)} -->\n', '', s, flags=re.S)
    if re.fullmatch(r'sec\d+|assertions', section):
        i = s.index(f'id="{section}"'); j = s.index('</p>', i) + 4           # after the section's first paragraph
    else:                                                                    # after the first paragraph that names the word
        k = s.index('<main>')
        m = re.search(r'<p>(?:(?!</p>).)*?' + re.escape(section) + r'(?:(?!</p>).)*?</p>', s[k:], re.S)
        if not m: raise SystemExit(f'  lesson {lesson}: no paragraph mentions {section}')
        j = k + m.end()
    s = s[:j] + '\n' + block + s[j:]
    f.write_text(s)


if TOO_WIDE: raise SystemExit('  labels too wide for their boxes:\n' + '\n'.join(TOO_WIDE))
for ident, (lesson, section, block) in D.items():
    insert(lesson, section, block, ident)
print(f'  {len(D)} diagrams written into lessons ' + ', '.join(sorted({l for l, _, _ in D.values()})))
