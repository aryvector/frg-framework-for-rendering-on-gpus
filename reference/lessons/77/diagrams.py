"""Lesson 77's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l77-route')
    boxes = [(150, ['Steps 1 to 6', 'measured first'], 'purple'), (80, ['Step 7', 'the files'], 'grey'),
             (190, ['Steps 8 to 12', 'App A: three formats'], 'blue'),
             (190, ['Steps 13 to 18', 'App B: rows and a tile'], 'green'), (80, ['Step 19', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def roofline():
    """Steps 2 and 3: the measured points, log-log (renders/make.out 8-12 and 16-20), and the blue kernel's two roofs."""
    s = Svg(760, 350, 'l77-roofline')
    x0, y0, w, h = 90, 30, 600, 240          # plot area
    def X(i): return x0 + (math.log2(i) - 0) / 8.0 * w        # 1 to 256 FLOPs a byte
    def Y(g): return y0 + h - (math.log2(g) - 4) / 5.0 * h     # 16 to 512 GFLOP/s
    s.line(x0, y0 + h, x0 + w, y0 + h)
    s.line(x0, y0, x0, y0 + h)
    for i in (1, 4, 16, 64, 256):
        s.text(X(i), y0 + h + 16, str(i), 11, INK, 'middle')
    for g in (16, 32, 64, 128, 256, 512):
        s.text(x0 - 8, Y(g) + 4, str(g), 11, INK, 'end')
    s.text(x0 + w / 2, y0 + h + 34, 'FLOPs a byte moved (8 bytes an element)', 12, INK, 'middle')
    s.text(20, 20, 'GFLOP/s, the course\'s GPU: two kernels, the same bytes, the count of FMAs known or not', 12, INK, bold=True)
    known = [(1, 29.89), (4, 115.68), (16, 283.29), (64, 75.15), (256, 81.38)]
    pushed = [(1, 27.52), (4, 61.11), (16, 75.43), (64, 85.68), (256, 83.16)]
    # The blue kernel's roofs: its bytes, the GB/s it reached at 1 FLOP a byte, times the intensity; its arithmetic, the
    # most GFLOP/s it reached. They meet where the two are equal.
    bytes_roof, ceiling = known[0][1], max(g for _, g in known)
    ridge = ceiling / bytes_roof
    s.line(X(1), Y(bytes_roof), X(ridge), Y(ceiling), dashed=True, col=COL['blue'][1])
    s.line(X(ridge), Y(ceiling), X(256), Y(ceiling), dashed=True, col=COL['blue'][1])
    for pts, col in ((known, 'blue'), (pushed, 'amber')):
        for (a, b), (c, d) in zip(pts, pts[1:]):
            s.line(X(a), Y(b), X(c), Y(d), col=COL[col][1])
        for a, b in pts:
            s.rect(X(a) - 4, Y(b) - 4, 8, 8, col)
    s.box(540, 196, 170, 26, ['blue: count in the code'], 'blue', 11)
    s.box(540, 228, 170, 26, ['amber: count pushed'], 'amber', 11)
    s.text(20, 322, f'dashed: the blue kernel\'s roofs, {bytes_roof:.2f} GB/s times the FLOPs a byte, and {ceiling:.2f} GFLOP/s; '
                    f'they meet at {ridge:.1f}', 12, INK)
    s.text(20, 342, 'from 64 FLOPs a byte both kernels keep a loop and fall to 75 to 86 GFLOP/s: Step 3 looks at the compiled code', 12, INK)
    return s.html()


def block_bytes():
    """Step 5 and App A: the bytes of one block of 4 x 4 texels in each format, drawn to scale (2 pixels a byte)."""
    s = Svg(760, 210, 'l77-bytes')
    s.text(20, 22, 'One block of 4 x 4 texels, the same 16 colours: its bytes in each format (2 pixels a byte)', 12, INK,
           bold=True)
    rows = [('R32G32B32A32_SFLOAT', 256, '16 bytes a texel: 256 bytes', 'blue'),
            ('R8G8B8A8_UNORM', 64, '4 bytes a texel: 64 bytes', 'green'),
            ('BC1_RGB_UNORM_BLOCK', 8, 'half a byte a texel: 8 bytes', 'amber')]
    for k, (name, n, words, col) in enumerate(rows):
        y = 44 + 52 * k
        s.text(20, y + 20, name, 12, INK)
        s.rect(190, y + 4, 2 * n, 24, col)
        s.text(190 + 2 * n + 10 if n < 200 else 196, y + 21 if n < 200 else y + 46, words, 12, INK)
    s.text(20, 200, 'A read of the whole image moves 64 MiB, 16 MiB or 2 MiB: fewer bytes, if bytes are what it waits for',
           12, INK)
    return s.html()


def rows_columns():
    """Step 5 and App B: texels laid row after row; along a row the next texel is the next 4 bytes, along a column a
    whole row further on. The arrangement drawn is LINEAR tiling's; the apps' images have the driver's own."""
    s = Svg(760, 286, 'l77-rows')
    s.text(20, 22, 'If 1024 x 1024 RGBA8 texels lie in memory row after row, 4096 bytes a row:', 12, INK, bold=True)
    x0, y0, c = 40, 44, 34
    for r in range(5):
        for col in range(8):
            colour = 'blue' if r == 1 and 2 <= col <= 6 else 'amber' if col == 4 and r != 1 else 'grey'
            if r == 1 and col == 4:
                colour = 'purple'
            s.rect(x0 + col * c, y0 + r * c, c - 4, c - 4, colour, rx=2)
    s.text(x0 + 8 * c + 4, y0 + 1 * c + 20, '...', 12, INK)
    s.text(x0, y0 + 5 * c + 14, 'along a row: 4 bytes a step', 12, INK)
    s.text(x0, y0 + 5 * c + 32, 'along a column: 4096 bytes a step', 12, INK)
    x = 400
    s.box(x, 44, 340, 52, ['blue: a row\'s 17 texels, 68 bytes side by side:', 'two of the 64-byte lines memory moves'],
          'blue', 12)
    s.box(x, 108, 340, 52, ['amber: a column\'s 17, each in a line of its own:', '17 lines moved for 68 bytes used'], 'amber', 12)
    s.box(x, 172, 340, 52, ['the tile: each texel brought in once a group,', 'then read from shared memory'], 'green', 12)
    s.text(20, 276, 'Row after row is LINEAR tiling. The apps\' images have OPTIMAL tiling, the driver\'s own arrangement: not measured.',
           12, INK)
    return s.html()


def line_tile():
    """App B's tiled.comp: a group's 80 entries along one line, who fills which, and what one invocation reads."""
    s = Svg(760, 230, 'l77-tile')
    s.text(20, 22, 'One group: 64 texels of a row (or a column), and its tile of 80 entries in shared memory', 12, INK,
           bold=True)
    x0, w = 30, 700
    def X(i): return x0 + i * w / 80
    s.box(X(0), 50, X(8) - X(0), 40, ['halo'], 'amber', 11)
    s.box(X(8), 50, X(72) - X(8), 40, ['entries 8 to 71: the group\'s own 64 texels'], 'blue', 12)
    s.box(X(72), 50, X(80) - X(72), 40, ['halo'], 'amber', 11)
    s.text(X(0), 44, 'entry 0: the texel 8 before the group', 11, INK)
    s.text(X(80), 44, 'entry 79: 8 after it', 11, INK, 'end')
    s.rect(X(20), 100, X(37) - X(20), 22, 'green')
    s.line(X(28.5), 100, X(28.5), 90, dashed=True)
    s.text(X(37) + 8, 116, 'invocation 20 reads entries 20 to 36: its own texel is entry 28', 12, INK)
    s.text(X(0), 150, 'invocation k fills entry k, and k + 64 when that is below 80: each entry once, 80 reads for 64 texels',
           12, INK)
    s.text(X(0), 170, 'then barrier(): every entry filled before any is read', 12, INK)
    s.text(X(0), 200, 'Straight from the image, the same texel is fetched 17 times, once by each invocation that needs it;',
           12, INK)
    s.text(X(0), 218, 'through the tile, once by its group (and once more by the group beside it, as a halo).', 12, INK)
    return s.html()


def clock():
    """App A and B's measuring: what the CPU's clock holds around one run."""
    s = Svg(760, 170, 'l77-clock')
    s.text(20, 22, 'One timed run, as the CPU sees it: steady_clock before, and after ImmediateSubmit returns', 12, INK,
           bold=True)
    parts = [(20, 120, ['record the', 'commands'], 'grey'), (150, 90, ['submit'], 'grey'),
             (250, 330, ['the GPU runs the dispatch'], 'blue'), (590, 150, ['the fence: wait,', 'then free'], 'grey')]
    for x, w, text, col in parts:
        s.box(x, 50, w, 50, text, col, 12)
    s.line(20, 112, 740, 112)
    s.text(20, 130, 'start', 12, INK)
    s.text(740, 130, 'stop', 12, INK, 'end')
    s.text(20, 156, 'The time holds all four: the work is made long (milliseconds) so the other three are small beside it.',
           12, INK)
    return s.html()


def picture_a():
    """App A's picture, schematically: three rows, one a format."""
    s = Svg(760, 330, 'l77-pica')
    names = [('R32G32B32A32_SFLOAT', '16 bytes a texel'), ('R8G8B8A8_UNORM', '4 bytes a texel'),
             ('BC1_RGB_UNORM_BLOCK', 'half a byte a texel')]
    for k, (name, size) in enumerate(names):
        y = 14 + 94 * k
        s.box(20, y, 220, 56, ['the whole gradient, as', 'this format gives it back'], 'blue', 12)
        s.box(256, y, 220, 56, ['what it lost, x 16, on grey:', 'a corner, four times larger'], 'purple', 12)
        s.rect(20, y + 62, 14, 22, 'green', rx=2)
        s.rect(42, y + 62, [448, 112, 14][k] * 0.48, 9, 'blue', rx=1)
        s.rect(42, y + 75, [448, 412, 437][k] * 0.48, 9, 'amber', rx=1)   # renders/times.out, 77a's third run
        s.text(500, y + 22, name, 12, INK, bold=True)
        s.text(500, y + 40, size, 12, INK)
    s.text(20, 300, 'green tile: every sum right', 12, INK)
    s.text(230, 300, 'blue bar: bytes a texel', 12, INK)
    s.text(420, 300, 'amber bar: the time (no check reads it)', 12, INK)
    s.text(20, 320, 'The amber bars are those of one run (renders/times.out, the third): they change from run to run.', 12, INK)
    return s.html()


def picture_b():
    """App B's picture, schematically: four panels."""
    s = Svg(760, 280, 'l77-picb')
    labels = [['way 0: rows, straight'], ['way 1: columns, straight'], ['way 2: rows, tiled'], ['way 3: columns, tiled']]
    for w, lab in enumerate(labels):
        x, y = 20 + 250 * (w % 2), 14 + 130 * (w // 2)
        s.box(x, y, 230, 80, lab + ['a corner of layer ' + str(w)], 'blue' if w < 2 else 'green', 12, bold_first=True)
        s.rect(x, y + 88, 230 if w < 2 else 230 * 1.25 / 17, 9, 'blue', rx=1)
        s.rect(x, y + 101, 230 * [0.92, 1.0, 0.73, 0.79][w], 9, 'amber', rx=1)   # renders/times.out, 77b's third run
    s.text(530, 40, 'blue bar: reads a texel,', 12, INK)
    s.text(530, 58, 'counted by the shader', 12, INK)
    s.text(530, 82, 'amber bar: the time', 12, INK)
    s.text(530, 100, '(no check reads it;', 12, INK)
    s.text(530, 118, 'here, one run\'s)', 12, INK)
    return s.html()


def encode_bc1():
    """Step 9: one block of 16 texels into 8 bytes, as the app packs it."""
    s = Svg(760, 236, 'l77-encode')
    s.text(20, 22, 'One BC1 block: 16 texels of the gradient into 8 bytes', 12, INK, bold=True)
    s.box(20, 40, 150, 64, ['16 texels,', 'texel 4y + x'], 'blue', 12)
    s.arrow(170, 72, 198, 72)
    s.box(200, 40, 170, 64, ['of each channel:', 'the largest, the smallest'], 'grey', 12)
    s.arrow(370, 72, 398, 72)
    s.box(400, 40, 160, 64, ['color0: the largest', 'color1: the smallest', 'each as R5G6B5'], 'amber', 12)
    s.arrow(560, 72, 588, 72)
    s.box(590, 40, 150, 64, ['color0 > color1:', 'four colours'], 'green', 12)
    s.text(20, 134, 'the four colours, as DecodeBc1Block gives them for codes 0 to 3:', 12, INK)
    names = ['code 0: color0', 'code 1: color1', 'code 2: (2 c0 + c1) / 3', 'code 3: (c0 + 2 c1) / 3']
    for k, name in enumerate(names):
        s.box(20 + 182 * k, 146, 172, 34, [name], 'purple', 11)
    s.text(20, 204, 'each texel: the code of the nearest of the four, the lowest code on a tie; PackBc1Block packs the two', 12, INK)
    s.text(20, 222, 'colours and the 16 codes. color0 equal to color1: one colour, every code 0.', 12, INK)
    return s.html()


def cells():
    """Step 10: the read. One invocation a cell of 8 x 8 texels; 64 texels in, one float out."""
    s = Svg(760, 226, 'l77-cells')
    s.text(20, 22, 'read.comp: one invocation a cell of 8 x 8 texels, summed into one float', 12, INK, bold=True)
    x0, y0, c = 30, 40, 18
    for r in range(8):
        for col in range(8):
            s.rect(x0 + col * c, y0 + r * c, c - 3, c - 3, 'blue', rx=2)
    s.text(x0, y0 + 8 * c + 14, 'cell (x, y): texels (8x, 8y)', 11, INK)
    s.text(x0, y0 + 8 * c + 30, 'to (8x + 7, 8y + 7)', 11, INK)
    s.arrow(190, 112, 238, 112)
    s.box(240, 84, 200, 56, ['64 texelFetch,', 'red + green + blue of each'], 'grey', 12)
    s.arrow(440, 112, 488, 112)
    s.box(490, 84, 250, 56, ['sums[y * 256 + x]:', 'one float, 4 bytes'], 'green', 12)
    s.text(240, 172, 'in: 1024, 256 or 32 bytes a cell (16, 4, half a byte a texel)', 12, INK)
    s.text(240, 190, 'out: 4 bytes a cell, whatever the format', 12, INK)
    s.text(240, 208, '256 x 256 cells: 32 x 32 groups of 8 x 8 invocations', 12, INK)
    return s.html()


def layers():
    """Step 14: the results, one image of four layers, and its five views."""
    s = Svg(760, 232, 'l77-layers')
    s.text(20, 22, 'The results: one image, four layers, five views', 12, INK, bold=True)
    ways = ['layer 0: rows, straight', 'layer 1: columns, straight', 'layer 2: rows, tiled', 'layer 3: columns, tiled']
    for w, name in enumerate(ways):
        y = 40 + 44 * w
        s.box(250, y, 230, 36, [name], 'blue' if w < 2 else 'green', 12)
        s.box(20, y, 190, 36, ['a 2D view of layer ' + str(w)], 'grey', 12)
        s.arrow(210, y + 18, 248, y + 18)
    s.box(530, 62, 210, 124, ['the image\'s own view:', 'a 2D array of all four', '', 'show.comp reads it,', 'sampler2DArray'], 'purple', 12)
    s.arrow(528, 124, 482, 124)
    s.text(20, 224, 'Way w writes through its own 2D view, as an image2D; the picture reads all four through one.', 12, INK)
    return s.html()
