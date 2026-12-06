"""Lesson 154's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l154-route')
    boxes = [(130, ['Steps 1 to 5', 'measured'], 'purple'), (90, ['Step 6', 'two files'], 'grey'),
             (100, ['Step 7', 'the panels'], 'blue'), (100, ['Step 8', 'the checks'], 'blue'), (100, ['Step 9', 'one path'], 'blue'),
             (100, ['Step 10', 'the passes'], 'blue'), (66, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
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


def submits():
    """Step 7: the submits, and the buffer they share."""
    s = Svg(760, 250, 'l154-submits')
    steps = [('the references', 'pass 0, mode 1 or 3', '64 frames a submit', 'amber'),
             ('divided on the CPU', 'by the frames', 'the reference written back', 'grey'),
             ('the frames', 'pass 0 x 8, pass 1', 'pass 2 x 3, pass 3', 'blue'),
             ('read back', 'the 256 x 256 image', 'the three checks', 'green')]
    x = 10
    for k, (a, b, c, col) in enumerate(steps):
        s.box(x, 14, 170, 64, [a, b, c], col, 11, bold_first=True)
        if k:
            s.arrow(x - 12, 46, x - 2, 46)
        x += 190
    names = ['path', 'depth', 'normal x 3', 'mean', 'square', 'length', 'ping', 'pong', 'var ping', 'var pong', 'reference']
    widths = [56, 56, 112, 56, 60, 60, 56, 56, 72, 72, 72]
    x = 10
    for n, w in zip(names, widths):
        s.box(x, 106, w, 40, [n], 'amber' if n == 'reference' else 'grey', 10)
        x += w + 2
    s.text(10, 180, 'One storage buffer, 13 x 16,384 floats, host visible so that the CPU can read the references and write one', 12, INK)
    s.text(10, 200, 'back. Every pass binds the output image, the references\' too, so it is GENERAL from the very first submit.', 12, INK)
    s.text(10, 220, 'A barrier after every dispatch; between submits, the host\'s writes before the shader, the shader\'s before the host.', 12, INK)
    return s.html()
