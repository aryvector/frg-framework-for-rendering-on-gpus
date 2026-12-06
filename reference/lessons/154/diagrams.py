"""Lesson 154's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l154-route')
    boxes = [(110, ['Steps 1 to 6', 'measured'], 'purple'), (64, ['Step 7', 'files'], 'grey'),
             (238, ['Steps 8 to 14', 'App A: a courtyard', 'in one frame'], 'blue'),
             (238, ['Steps 15 to 20', 'App B: the courtyard', 'for less'], 'green'), (60, ['Step 21', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 18, w, 58, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def path():
    """Steps 1 and 9: one path, vertex by vertex."""
    s = Svg(760, 330, 'l154-path')
    items = [('a camera ray', 'from Lesson 147\'s second eye, at the target', 'Lesson 134', 'grey'),
             ('at the surface: direct light', 'RIS of 8 over the 32 lights, one shadow ray', 'Lessons 140, 145, 146', 'blue'),
             ('a cosine-weighted bounce', 'throughput x albedo: cosine and pdf cancel', 'Lessons 134, 135', 'blue'),
             ('from the second bounce: roulette', 'survive with min(4 x throughput, 0.95), divide', 'Lesson 142', 'amber'),
             ('8 frames accumulated', 'a mean and a mean square: the variance', 'Lessons 138, 152', 'green'),
             ('3 a-trous passes', 'by depth, normal and variance', 'Lessons 151, 152', 'green')]
    for k, (a, b, c, col) in enumerate(items):
        y = 12 + k * 46
        s.box(10, y, 250, 38, [a], col, 12, bold_first=True)
        s.box(270, y, 330, 38, [b], 'grey', 11)
        s.text(612, y + 24, c, 11, SOFT)
        if k:
            s.arrow(135, y - 8, 135, y - 1)
    s.text(10, 300, 'Direct light at every surface, up to 8; most paths end by escaping at their first bounce (14,787 of 16,384).', 12, INK)
    s.text(10, 320, 'Each stage was checked alone in its own lesson. Here they run together, and the question is whether the whole is right.', 12, INK)
    return s.html()


def checks():
    """Steps 2 and 8: three checks, each covering what the others cannot."""
    s = Svg(760, 260, 'l154-checks')
    rows = [('1. direct light, against exact', 'one surface, no bounce, 256 paths, against the sum over the lights',
             'the camera, the normals, RIS, the shadow rays', 'blue'),
            ('2. the renderer against itself', 'roulette (mode 1) against none (mode 3), 2,048 paths, up to 8 surfaces',
             'roulette: it changes the noise, never the mean', 'amber'),
            ('3. the frame against the reference', 'each panel, pixel by pixel, against 2,048 paths',
             'accumulation and the denoiser', 'green')]
    for k, (a, b, c, col) in enumerate(rows):
        y = 14 + k * 64
        s.box(10, y, 230, 56, [a], col, 12, bold_first=True)
        s.box(250, y, 500, 56, [b, 'checks: ' + c], 'grey', 11)
    s.text(10, 222, 'With bounces, no formula gives a pixel\'s value. So each check takes a part where one does, or compares the', 12, INK)
    s.text(10, 242, 'renderer with itself where only the noise may differ, or the fast answer with the slow one.', 12, INK)
    return s.html()


def frame():
    """Steps 5 and 10: App A's five passes, the images between them, and what the graph records."""
    s = Svg(760, 330, 'l154-frame')
    passes = [('1. G-buffer', 'raster, 3 images', 'blue'), ('2. shadows', 'a ray query a pixel', 'amber'),
              ('3. bounce', 'two rays a pixel', 'amber'), ('4. filter', '4 a-trous passes', 'green'),
              ('5. compose', 'the picture', 'purple')]
    for k, (a, b, col) in enumerate(passes):
        x = 10 + k * 150
        s.box(x, 14, 136, 50, [a, b], col, 11, bold_first=True)
        if k:
            s.arrow(x - 13, 39, x - 2, 39)
    rows = [('albedo', 'CA', '', '', '', 'SR'), ('position', 'CA', 'SR', 'SR', 'SR', 'SR'),
            ('normal', 'CA', 'SR', 'SR', 'SR', ''), ('depth', 'DA', '', '', '', ''),
            ('sunlight', '', 'SW', '', '', 'SR'), ('bounce', '', '', 'SW', 'SR', 'SR'),
            ('ping, pong', '', '', '', 'SW / SR', 'SR'), ('picture', '', '', '', '', 'SW')]
    for r, row in enumerate(rows):
        y = 84 + r * 24
        s.text(10, y + 15, row[0], 11, INK, bold=True)
        for k, u in enumerate(row[1:]):
            if u:
                s.box(78 + k * 150, y, 60, 20, [u], 'grey', 10)
    s.text(10, 290, 'CA colour attachment, DA depth attachment, SR storage read, SW storage write (FrameGraph::Usage).', 12, INK)
    s.text(10, 310, 'At each change of use the graph asks BarrierFor (Lesson 66); a read after a read in one layout needs none: 20 barriers.', 12, INK)
    return s.html()


def thrifty():
    """Steps 5 and 16 to 20: App B's frame, and the check a frame later."""
    s = Svg(760, 250, 'l154-thrifty')
    steps = [('task shader', '48 patches tested,', 'the kept launched', 'blue'),
             ('mesh shaders', 'one patch each:', 'the G-buffer', 'blue'),
             ('rates.comp', 'a rate a tile:', 'edges, near 1 x 1', 'amber'),
             ('the light', 'a fragment shader', 'the tiles\' rates', 'amber'),
             ('panel.comp', 'view, rates,', 'the verdicts', 'purple')]
    for k, (a, b, c, col) in enumerate(steps):
        x = 10 + k * 150
        s.box(x, 14, 136, 64, [a, b, c], col, 11, bold_first=True)
        if k:
            s.arrow(x - 13, 46, x - 2, 46)
    s.box(10, 120, 286, 50, ['the list', 'each kept patch\'s number, by atomicAdd'], 'grey', 11, bold_first=True)
    s.box(330, 120, 420, 50, ['the check, a frame later (Lesson 112)', 'how many times each patch is in the list, against the CPU\'s test'],
          'green', 11, bold_first=True)
    s.arrow(80, 80, 80, 118)
    s.arrow(298, 145, 328, 145)
    s.text(10, 200, 'App A\'s bounce and filter run between the rates and the light. The rates are applied by the GPU', 12, INK)
    s.text(10, 220, 'where it offers VK_KHR_fragment_shading_rate, and emulated in the light\'s fragment shader where it does not.', 12, INK)
    return s.html()
