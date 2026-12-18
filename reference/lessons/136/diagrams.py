"""Lesson 136's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l136-route')
    boxes = [(132, ['Steps 1 to 7', 'the background'], 'purple'), (74, ['Step 8', 'the files'], 'grey'),
             (230, ['Steps 9 to 13', 'App A: darts and a shade'], 'blue'),
             (210, ['Steps 14 to 19', 'App B: the poster'], 'green'), (66, ['Step 20', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def sqrtn():
    """Steps 2 and 3: the spread of an average against its samples, predicted and measured."""
    s = Svg(760, 300, 'l136-sqrtn')
    s.text(20, 18, 'the spread of a band\'s pixels against their samples, both on log scales: case 1 of make.out', 12, INK, bold=True)
    x0, y0, w, h = 110, 250, 560, 200
    def X(n): return x0 + (math.log2(n) - 2) / 6 * w
    def Y(sd): return y0 - (math.log2(sd) - math.log2(0.01)) / (math.log2(0.2) - math.log2(0.01)) * h
    ax = x0 - 30                     # the axes start left of the first point, so no point sits on an axis
    s.line(ax, y0, x0 + w, y0, col=SOFT)
    s.line(ax, y0, ax, y0 - h, col=SOFT)
    s.text(ax, y0 - h - 10, 'spread', 10, SOFT, 'middle')
    for n in (4, 16, 64, 256):
        s.line(X(n), y0, X(n), y0 + 5, col=SOFT)
        s.text(X(n), y0 + 18, f'{n} samples', 10, SOFT, 'middle')
    for sd in (0.0125, 0.025, 0.05, 0.1, 0.2):
        s.line(ax - 5, Y(sd), ax, Y(sd), col=SOFT)
        s.text(ax - 8, Y(sd) + 4, f'{sd:g}', 10, SOFT, 'end')
    s.line(X(4), Y(0.298 / 2), X(256), Y(0.298 / 16), col=BLUE)
    for n, sd in ((4, 0.1475), (16, 0.0735), (64, 0.0375), (256, 0.0189)):
        s.rect(X(n) - 4, Y(sd) - 4, 8, 8, 'red', rx=4)
        s.text(X(n) + 10, Y(sd) - 8, f'{sd}', 10, RED)
    s.text(X(16) + 40, Y(0.12), '0.298 / sqrt(N): four times the samples, half the spread', 11, BLUE)
    s.text(x0 + w / 2, y0 + 36, 'measured in Step 3 (red) and predicted (blue)', 10, SOFT, 'middle')
    return s.html()


def seed():
    """Steps 4 and 8: where a pixel's random numbers come from, and the two ways to lose them."""
    s = Svg(760, 250, 'l136-seed')
    s.box(10, 20, 250, 56, ['the seed', 'a hash of x, y and a constant C'], 'blue', 12, bold_first=True)
    s.arrow(260, 48, 298, 48)
    s.box(300, 20, 200, 56, ['the state hashed again', 'a number in [0, 1)'], 'purple', 12, bold_first=True)
    s.arrow(500, 48, 538, 48)
    s.box(540, 20, 210, 56, ['two numbers a sample:', 'cos(theta) and the azimuth'], 'green', 12)
    s.path('M400,76 C400,100 330,100 330,78')
    s.text(420, 100, 'again, for the next number', 10, SOFT)
    s.box(10, 130, 360, 90, ['the pixel left out: a hash of C alone', 'every pixel draws the same numbers:', 'one estimate, copied everywhere;',
                             'no spread at all, the band\'s mean a single guess'], 'red', 12, bold_first=True)
    s.box(390, 130, 360, 90, ['C left out', 'pixel (0, 0): the hash of 0 is 0,', 'and hashed again it is 0, for ever:',
                              'cos(theta) 0 every time, the pixel black'], 'red', 12, bold_first=True)
    s.text(10, 242, 'C = 0x9E3779B9 keeps (0, 0) off 0; Lesson 139 builds better random numbers than this hash chain.', 11, INK)
    return s.html()


def darts():
    """Steps 5 and 11: one pixel's darts, and the share that lands."""
    s = Svg(760, 250, 'l136-darts')
    s.text(20, 20, 'one pixel, one frame: 4 darts at the unit square, each two random numbers (x, y)', 12, INK, bold=True)
    x0, y0, side = 40, 220, 180
    s.rect(x0, y0 - side, side, side, 'grey')
    s.path(f'M{x0 + side},{y0} A{side},{side} 0 0 0 {x0},{y0 - side}', arrow=False)
    for (u, v, inside) in ((0.21, 0.62, True), (0.55, 0.30, True), (0.83, 0.71, False), (0.40, 0.85, True)):
        s.rect(x0 + u * side - 4, y0 - v * side - 4, 8, 8, 'blue' if inside else 'red', rx=4)
    s.text(x0, y0 + 16, '0', 10, SOFT, 'middle')
    s.text(x0 + side, y0 + 16, '1', 10, SOFT, 'middle')
    s.text(x0 - 10, y0 - side + 4, '1', 10, SOFT, 'end')
    s.box(260, 40, 230, 70, ['inside: x * x + y * y < 1', 'the quarter circle covers', 'pi / 4 of the square'], 'blue', 11, bold_first=True)
    s.box(260, 130, 230, 70, ['this frame: 3 of 4 inside', 'the estimate 0.75', 'the truth 0.785'], 'amber', 11, bold_first=True)
    s.box(520, 40, 220, 160, ['16 frames: 64 darts', 'one frame spreads by', 'sqrt(0.785 x 0.215 / 4) = 0.205', 'the mean of 16 by a quarter:',
                              '0.051', 'every pixel its own darts,', 'every frame new ones'], 'green', 11, bold_first=True)
    s.arrow(492, 165, 518, 140)
    return s.html()


def mean():
    """Step 13: the running mean by hand: what each frame weighs."""
    s = Svg(760, 230, 'l136-mean')
    s.text(20, 20, 'the running mean: mean = before + (estimate - before) / (k + 1), at frame k', 12, INK, bold=True)
    for k in range(4):
        x = 20 + k * 185
        s.box(x, 40, 170, 56, [f'frame {k}', f'weighs 1 / {k + 1}' if k else 'the estimate itself'], 'blue', 11, bold_first=True)
        if k:
            s.arrow(x - 14, 68, x - 2, 68)
    s.text(20, 124, 'after frame k every frame so far weighs 1 / (k + 1): the plain average, without keeping the frames.', 11, INK)
    s.box(20, 140, 350, 70, ['weigh each new frame one half', 'the last frames count most: the grain of', 'about 3 frames, not 16'], 'red', 11, bold_first=True)
    s.box(390, 140, 350, 70, ['the same seed every frame', 'every frame draws the same darts: the mean', 'of 16 copies is one frame'], 'red', 11, bold_first=True)
    return s.html()


def poster():
    """Steps 5 and 18: App B's panels, its errors and the reduction of a panel."""
    s = Svg(760, 250, 'l136-poster')
    s.text(20, 20, 'one group a panel: 256 invocations, each summing every 256th pixel, then a tree', 12, INK, bold=True)
    for k, n in enumerate(('1', '4', '16', '64', '256', 'exact')):
        s.box(20 + k * 120, 34, 110, 40, [f'{n}' + (' samples' if k < 5 else ''), f'panel {k}'], 'blue' if k < 5 else 'amber', 11, bold_first=True)
    s.text(20, 98, 'each pixel on a ball writes (estimate - exact) squared, in light, before the curve; each pixel off it 0', 11, INK)
    xs = [40 + 80 * k for k in range(8)]
    for x in xs:
        s.rect(x, 112, 40, 20, 'grey')
    for k in range(4):   # stride 4: entry k adds entry k + 4
        s.arrow(xs[k] + 20, 134, xs[k] + 20, 152)
        s.arrow(xs[k + 4] + 20, 134, xs[k] + 28, 152)
        s.rect(xs[k], 154, 40, 20, 'grey')
    s.text(700, 126, 'stride 4', 10, SOFT, 'end')
    s.text(700, 168, 'stride 2, 1 ...', 10, SOFT, 'end')
    s.text(20, 200, 'a barrier() after every step: each step reads what other invocations wrote in the step before.', 11, INK)
    s.text(20, 220, 'invocation 0: the error, the root of (sum of squares) over the panel\'s 128 x 128 pixels; the bar stands that times 800 pixels.', 11, INK)
    return s.html()
