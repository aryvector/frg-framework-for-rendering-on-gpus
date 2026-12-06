"""Lesson 133's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l133-route')
    boxes = [(170, ['Steps 1 to 6', 'costs, measured'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (120, ['Step 8', 'the fit'], 'blue'), (120, ['Step 9', 'an option'], 'blue'),
             (110, ['Step 10', 'the choice'], 'blue'), (80, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def _run1():
    """Run 1 of renders/timing.out (make.sh writes it): the five trace medians as (rays, ms), the fixed part, the slope."""
    import re
    text = (Path(__file__).resolve().parent / 'renders' / 'timing.out').read_text()
    run = text.split("a run on the course's GPU:")[1]
    points = [(16384 * int(r), float(ms)) for r, ms in re.findall(r'trace,\s+(\d+) rays? +a pixel:\s+([\d.]+) ms', run)]
    fit = re.search(r'FitLinearCost: ([\d.]+) ms fixed, ([\d.]+) ms per million rays', run)
    assert len(points) == 5 and fit, 'timing.out: run 1 not as expected'
    return points, float(fit.group(1)), float(fit.group(2))


def line():
    """Steps 2 and 8: run 1's five medians against the rays, and the fitted line, read from renders/timing.out."""
    import math
    points, fixed, slope = _run1()
    s = Svg(760, 300, 'l133-line')
    s.text(20, 18, 'run 1 of timing.out: the trace pass\'s median milliseconds against its rays, and FitLinearCost\'s line', 12, INK, bold=True)
    top = max(10, 2 * math.ceil(max(ms for _, ms in points + [(0, fixed + slope * 0.262144)]) / 2))
    x0, y0, w, h = 90, 250, 600, 200
    def X(rays): return x0 + rays / 262144 * w
    def Y(ms): return y0 - ms / top * h
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    s.line(x0, y0, x0, y0 - h, col=SOFT)
    for r in (0, 65536, 131072, 196608, 262144):
        s.line(X(r), y0, X(r), y0 + 5, col=SOFT)
        s.text(X(r), y0 + 18, f'{r:,}', 10, SOFT, 'middle')
    s.text(x0 + w / 2, y0 + 34, 'rays (16,384 pixels x rays a pixel)', 10, SOFT, 'middle')
    for ms in range(0, top + 1, top // 5 if top % 5 == 0 else 2):
        s.text(x0 - 8, Y(ms) + 4, f'{ms} ms', 10, SOFT, 'end')
    s.line(X(0), Y(fixed), X(262144), Y(fixed + slope * 0.262144), col=BLUE)
    for rays, ms in points:
        s.rect(X(rays) - 4, Y(ms) - 4, 8, 8, 'red', rx=4)
    s.text(X(0) + 8, Y(fixed) + 20, f'fixed: {fixed:.3f} ms, the line at 0 rays', 10, BLUE)
    s.text(X(140000), Y(fixed + slope * 0.140000) + 22, f'{slope:.2f} ms per million rays', 10, BLUE)
    return s.html()


def greedy():
    """Steps 4 and 10: the best ratio first against every combination, the test's numbers."""
    s = Svg(760, 260, 'l133-greedy')
    s.text(20, 18, 'a budget of 10 ms; occlusion small (2 ms, quality 3) or large (8 ms, 9); shadows (2 ms, 1)', 12, INK, bold=True)
    s.box(20, 44, 340, 150, ['the best quality a millisecond first', 'occlusion: small, 3 / 2 = 1.5 a ms,', 'beats large, 9 / 8 = 1.125 a ms',
                             'shadows: 1 / 2 a ms, and room: taken', '', 'quality 4, in 4 ms'], 'red', 12, bold_first=True)
    s.box(400, 44, 340, 150, ['every combination', 'off + off: 0; off + shadows: 1', 'small + off: 3; small + shadows: 4',
                              'large + off: 9; large + shadows: 10, in 10 ms', '', 'quality 10, the most that fits'], 'green', 12, bold_first=True)
    s.text(20, 226, 'Two effects of three and two options are six combinations; eight effects of eight options, 16.8 million.', 11, INK)
    s.text(20, 244, 'Trying them all is right while the effects and options are few, as a frame\'s are.', 11, INK)
    return s.html()


def counter():
    """Step 10: the combinations in the order the counter makes them, the first index turning fastest."""
    s = Svg(760, 250, 'l133-counter')
    s.text(20, 18, 'at = {occlusion, shadows}: occlusion has 3 options (off, small, large), shadows 2 (off, on)', 12, INK, bold=True)
    combos = [(0, 0), (1, 0), (2, 0), (0, 1), (1, 1), (2, 1)]
    x, w, gap = 20, 100, 24
    for k, (a, b) in enumerate(combos):
        bx = x + k * (w + gap)
        s.box(bx, 44, w, 46, [f'{{{a}, {b}}}', f'{k + 1} of 6'], 'blue' if b == 0 else 'green', 12, bold_first=True)
        if k:
            s.arrow(bx - gap + 2, 67, bx - 2, 67)
    s.text(20, 120, 'Each turn: add 1 to at[0]. {0, 0} to {1, 0} to {2, 0}: at[0] counts up, nothing carries.', 11, INK)
    s.text(20, 140, 'After {2, 0}, at[0] reaches 3, the occlusion\'s count: it goes back to 0 and carries 1 into at[1]: {0, 1}.', 11, INK)
    s.text(20, 160, 'After {2, 1}, at[0] carries again; at[1] reaches 2, the shadows\' count, goes back to 0 and carries on,', 11, INK)
    s.text(20, 180, 'past the last effect: every combination has been tried, and the loop stops.', 11, INK)
    s.text(20, 210, 'In words: add 1 at the first index; each index that reaches its count goes to 0 and carries into the next.', 11, BLUE)
    s.text(20, 232, 'A carry that never moves on to the next index turns at[0] round for ever: on Linux the tests stop it after 10 s.', 11, RED)
    return s.html()


def option():
    """Step 9: RaysFor and OptionMs, with the test's numbers (Test133TraceBudget.cpp)."""
    s = Svg(760, 330, 'l133-option')
    s.text(20, 18, 'RaysFor: two rays a pixel at half of 1,921 by 1,080', 12, INK, bold=True)
    s.box(20, 34, 200, 62, ['the scale', '0.5 is above 0: kept', '(0 or below: taken as 0)'], 'blue', 11, bold_first=True)
    s.box(260, 34, 220, 62, ['each axis, rounded down', '1,921 x 0.5 = 960.5: 960', '1,080 x 0.5 = 540: 540'], 'blue', 11, bold_first=True)
    s.box(520, 34, 220, 62, ['times rays a pixel, in 64 bits', '960 x 540 x 2', '= 1,036,800 rays'], 'green', 11, bold_first=True)
    s.arrow(222, 65, 258, 65)
    s.arrow(482, 65, 518, 65)
    s.text(20, 120, 'In 32 bits, 65,536 x 65,536 x 1 is 2^32 and wraps to 0; as uint64_t it stays 4,294,967,296.', 11, INK)
    s.text(20, 152, 'OptionMs: 3 ms fixed and 1 ms a million rays, at 1,000 by 1,000 (one ray a pixel is a million rays)', 12, INK, bold=True)
    x0, k = 200, 70
    rows = [('off, 0 rays', [], '0 ms: no rays, so no fixed cost'),
            ('one ray', [(3, 'blue'), (1, 'green')], '3 + 1 = 4 ms'),
            ('one ray and a filter', [(3, 'blue'), (1, 'green'), (2, 'purple')], '3 + 1 + 2 = 6 ms'),
            ('the filter alone, 0 rays', [(2, 'purple')], '2 ms: extraMs only')]
    for n, (label, parts, total) in enumerate(rows):
        y = 170 + n * 28
        s.text(x0 - 10, y + 14, label, 11, INK, 'end')
        x = x0
        for ms, col in parts:
            s.rect(x, y, ms * k, 20, col, rx=2)
            x += ms * k
        s.text(x + 10, y + 14, total, 11, INK)
    s.rect(20, 296, 14, 14, 'blue', rx=2)
    s.text(40, 308, 'fixed: only if it traces', 11, INK)
    s.rect(230, 296, 14, 14, 'green', rx=2)
    s.text(250, 308, 'its rays through the line', 11, INK)
    s.rect(450, 296, 14, 14, 'purple', rx=2)
    s.text(470, 308, 'extraMs: paid either way', 11, INK)
    return s.html()
