"""Lesson 149's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l149-route')
    boxes = [(186, ['Steps 1 to 6', 'reservoirs and bias, measured'], 'purple'), (76, ['Step 7', 'one file'], 'grey'),
             (122, ['Step 8', 'every reservoir'], 'blue'), (122, ['Step 9', 'the bias, as z'], 'blue'),
             (122, ['Step 10', 'renders needed'], 'blue'), (62, ['Step 11', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    assert x - 10 <= 750, x
    return s.html()


def rules():
    """Steps 2 and 8: a reservoir's 16 bytes, and the five rules ValidateReservoirs checks them against."""
    s = Svg(760, 330, 'l149-rules')
    fields = [('light', 'uint32_t sample'), ('weightSum', 'float'), ('count', 'uint32_t'), ('W', 'float contributionWeight')]
    x = 10
    for name, kind in fields:
        s.box(x, 14, 180, 44, [name, kind], 'blue', 11, bold_first=True)
        x += 186
    rows = [('notFinite', 'W or weightSum is NaN or infinite', 'Step 5: one NaN W; or a 0 / 0, an overflow', 'amber'),
            ('negative', 'W or weightSum below 0', 'Step 5: W\'s sign wrong', 'amber'),
            ('lightOutOfRange', 'W > 0, and light >= the light count', 'an index past the table', 'grey'),
            ('countOverCap', 'count above the cap', 'Step 5: the history cap left out', 'amber'),
            ('weightWithoutCount', 'W > 0, and count 0', 'a weight that stands for nothing', 'grey')]
    s.text(10, 84, 'the rule', 12, INK, bold=True)
    s.text(186, 84, 'broken when', 12, INK, bold=True)
    s.text(470, 84, 'what made it here', 12, INK, bold=True)
    for k, (name, when, made, col) in enumerate(rows):
        y = 94 + k * 36
        s.box(10, y, 166, 30, [name], 'purple', 11, bold_first=True)
        s.box(186, y, 274, 30, [when], 'grey', 11)
        s.box(470, y, 280, 30, [made], col, 11)
    s.text(10, 294, 'Each rule broken is counted on its own; a reservoir that breaks any is counted once in bad, and the first', 12, INK)
    s.text(10, 314, 'such index is kept, to look at. An empty reservoir, all zeros, breaks none: it is a pixel that kept nothing.', 12, INK)
    return s.html()


def bias():
    """Steps 3 and 9: Lesson 148's Part 1 band D rendered six times; the mean of the six, its standard error, and z."""
    s = Svg(760, 320, 'l149-bias')
    means = [0.2617, 0.2573, 0.2571, 0.2565, 0.2593, 0.2592]          # make.out, case 1, band D, seeds 0 to 5
    lo, hi, x0, x1 = 0.2550, 0.2630, 40, 720

    def X(v):
        return x0 + (v - lo) / (hi - lo) * (x1 - x0)
    mean = sum(means) / 6
    se = (sum((m - mean) ** 2 for m in means) / 5) ** 0.5 / 6 ** 0.5
    assert abs(mean - 0.2585) < 0.00005 and abs(se - 0.0008) < 0.00005, (mean, se)   # as make.out prints them
    y = 110
    s.line(x0, y, x1, y, col=SOFT)
    for v in (0.2550, 0.2570, 0.2590, 0.2610, 0.2630):
        s.line(X(v), y - 4, X(v), y + 4, col=SOFT)
        s.text(X(v), y + 20, f'{v:.4f}', 11, SOFT, 'middle')
    s.rect(X(mean - 3 * se), y - 44, X(mean + 3 * se) - X(mean - 3 * se), 18, 'green', 3)
    for k, m in enumerate(means):
        s.rect(X(m) - 5, y - 16 - (k % 2) * 8, 10, 10, 'blue' if k else 'amber', 5)
    s.line(X(0.2586), 26, X(0.2586), y + 4, dashed=True, col=RED)
    s.text(X(0.2586) - 6, 38, 'exact 0.2586', 11, RED, 'end')
    s.text(X(0.2617), y - 54, 'seed 0: 0.2617', 11, AMBER, 'middle')
    s.text(40, y + 44, 'Green: the mean of the six, 0.2585, give or take 3 standard errors. Dashed red: the exact value.', 11, INK)
    s.text(10, 184, 'Each dot is one render\'s mean of band D, a different seed each. Seed 0 alone, Lesson 148\'s Step 3 render,', 12, INK)
    s.text(10, 204, 'looks 1.2% high; the six scatter by 0.0019, so their mean is uncertain by 0.0019 / sqrt(6) = 0.0008, the', 12, INK)
    s.text(10, 224, 'standard error. The exact value is inside the green range: z, the bias in standard errors, is -0.10.', 12, INK)
    s.box(10, 242, 236, 56, ['standard error', 'spread / sqrt(renders)'], 'grey', 11, bold_first=True)
    s.box(262, 242, 236, 56, ['z', '(mean - exact) / standard error'], 'amber', 11, bold_first=True)
    s.box(514, 242, 236, 56, ['significant', 'when |z| > 3'], 'green', 11, bold_first=True)
    return s.html()


def estimate():
    """Step 9: EstimateBias, in the order it decides."""
    return flow('l149-estimate', [
        ('start', ['EstimateBias(renderMeans, exact, threshold)']),
        ('if', ['no renders', 'nothing to average'], ['standardError infinite,', 'the rest 0, never significant'], 'grey', 'exit'),
        ('do', ['the mean of the means, and the bias:', 'that mean less the exact value']),
        ('if', ['fewer than 2 renders', 'nothing to measure a spread with'],
         ['standardError infinite,', 'z 0, never significant'], 'grey', 'exit'),
        ('do', ['the spread, dividing by renders - 1;', 'the standard error: the spread over sqrt(renders)']),
        ('if', ['standardError within 1e-12 x the larger of 1 and |mean|', 'only rounding crumbs: renders identical'],
         ['z 0 if the bias is that small too,', 'else infinite, with the bias\'s sign;', 'then significant as below'], 'red', 'exit'),
        ('do', ['z: the bias in standard errors, its sign kept']),
        ('end', ['significant when |z| is past the threshold, not on it']),
    ], main_w=380, side_w=300, size=12).html()


def tools():
    """Step 5: the four broken renderers, and which of the two checks sees each."""
    s = Svg(760, 276, 'l149-tools')
    s.box(250, 12, 240, 40, ['EstimateBias, six renders'], 'blue', 12, bold_first=True)
    s.box(500, 12, 250, 40, ['ValidateReservoirs, every reservoir'], 'blue', 12, bold_first=True)
    rows = [('the combined count not summed', ('z +178 to +315 in B to D', 'red'), ('nothing: every one sane', 'grey')),
            ("W's sign wrong", ('z -inf to -43, every band', 'red'), ('negative, nearly all', 'red')),
            ('the history cap left out', ('nothing: every |z| under 1.3', 'grey'), ('countOverCap, in band D', 'red')),
            ('one NaN W, one pixel, frame 0', ('z -4.37 in band D', 'red'), ('notFinite 8,671, in band D', 'red'))]
    for k, (name, a, b) in enumerate(rows):
        y = 62 + k * 46
        s.box(10, y, 230, 38, [name], 'amber', 11, bold_first=True)
        s.box(250, y, 240, 38, [a[0]], a[1], 11)
        s.box(500, y, 250, 38, [b[0]], b[1], 11)
    s.text(10, 268, 'Red: found. Each check misses a bug the other finds; a renderer is checked with both.', 12, INK)
    return s.html()


def detect():
    """Steps 6 and 10: how many renders a bias needs, and the step back."""
    s = Svg(760, 316, 'l149-detect')
    s.box(10, 14, 230, 62, ['the ratio', '3 x spread / |bias|'], 'grey', 12, bold_first=True)
    s.arrow(240, 45, 262, 45)
    s.box(264, 14, 230, 62, ['squared, then the ceiling', 'z reaches 3 on average'], 'amber', 12, bold_first=True)
    s.arrow(494, 45, 516, 45)
    s.box(518, 14, 232, 62, ['at least 2', 'one render has no spread'], 'green', 12, bold_first=True)
    s.box(10, 96, 360, 56, ['bias 0.001, spread 0.05', 'squared: 22,500.000000000007'], 'grey', 11, bold_first=True)
    s.arrow(370, 124, 392, 124)
    s.box(394, 96, 356, 56, ['the ceiling: 22,501, one too many', 'stepped back: 22,500 already suffices'], 'red', 11, bold_first=True)
    s.box(10, 166, 360, 50, ['a bias of 0, or a count past 32 bits', 'bias 0.001, spread 100: 9e10'], 'grey', 11, bold_first=True)
    s.arrow(370, 191, 392, 191)
    s.box(394, 166, 356, 50, ['UINT32_MAX', 'no count shows it, or none that fits'], 'red', 11, bold_first=True)
    s.text(10, 250, 'The count grows with the square: a bias ten times smaller needs a hundred times the renders. On the', 12, INK)
    s.text(10, 270, 'bands of Lesson 148\'s Part 1, z reaches 3 on average after 3 to 8 renders for a 1% bias, 257 to 724 for', 12, INK)
    s.text(10, 290, '0.1%; at that count the bias is found about one time in two. Lesson 138 found the same trap in FramesToReach.', 12, INK)
    return s.html()
