"""Lesson 145's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l145-route')
    boxes = [(150, ['Steps 1 to 6', 'reservoirs, measured'], 'purple'), (70, ['Step 7', 'one file'], 'grey'),
             (100, ['Step 8', 'offer one'], 'blue'), (100, ['Step 9', 'the weight W'], 'blue'),
             (100, ['Step 10', 'combine'], 'blue'), (100, ['Step 11', 'the GPU form'], 'blue'), (60, ['Step 12', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def stream():
    """Steps 1 and 8: four candidates offered one at a time, weights 1, 2, 3, 4, and the chance each is kept."""
    s = Svg(760, 200, 'l145-stream')
    rows = [('candidate 0, weight 1', 'sum 1', 'kept: 1 / 1', 'kept to the end: 1 x 1/3 x 3/6 x 6/10 = 1/10'),
            ('candidate 1, weight 2', 'sum 3', 'kept: 2 / 3', 'kept to the end: 2/3 x 3/6 x 6/10 = 2/10'),
            ('candidate 2, weight 3', 'sum 6', 'kept: 3 / 6', 'kept to the end: 3/6 x 6/10 = 3/10'),
            ('candidate 3, weight 4', 'sum 10', 'kept: 4 / 10', 'kept to the end: 4/10')]
    for k, (a, b, c, d) in enumerate(rows):
        y = 14 + k * 46
        s.box(10, y, 180, 38, [a], 'blue', 11, bold_first=True)
        s.box(200, y, 80, 38, [b], 'grey', 11)
        s.box(290, y, 100, 38, [c], 'amber', 11)
        s.text(404, y + 24, d, 11, INK)
    return s.html()


def ris():
    """Steps 2 and 9: resampled importance sampling, from candidates to one estimate."""
    s = Svg(760, 105, 'l145-ris')
    s.box(10, 20, 220, 70, ['M candidates', 'x from p, uniform here', 'cheap: no shadow ray'], 'grey', 11, bold_first=True)
    s.arrow(230, 55, 256, 55)
    s.box(258, 20, 230, 70, ['each offered with w = p_hat / p', 'p_hat = x: a cheap guess at f', 'one kept, y'], 'amber', 11, bold_first=True)
    s.arrow(488, 55, 514, 55)
    s.box(516, 20, 234, 70, ['W = (sum of w) / (M p_hat(y))', 'f(y) x W: the estimate', 'f evaluated once'], 'green', 11, bold_first=True)
    return s.html()


def combine():
    """Steps 4 and 10: two reservoirs combined, as one that saw all their candidates."""
    s = Svg(760, 165, 'l145-combine')
    s.box(10, 20, 220, 56, ['reservoir a', 'kept y_a, W_a, M_a = 4'], 'blue', 12, bold_first=True)
    s.box(10, 96, 220, 56, ['reservoir b', 'kept y_b, W_b, M_b = 4'], 'blue', 12, bold_first=True)
    s.arrow(230, 48, 290, 78)
    s.arrow(230, 124, 290, 94)
    s.box(292, 50, 260, 70, ['offered as one candidate each', 'w = p_hat_here(y) x W x M', 'target p_hat_here(y)'], 'amber', 11, bold_first=True)
    s.arrow(552, 85, 578, 85)
    s.box(580, 50, 170, 70, ['the combined', 'count M_a + M_b = 8', 'then finalised'], 'green', 11, bold_first=True)
    return s.html()
