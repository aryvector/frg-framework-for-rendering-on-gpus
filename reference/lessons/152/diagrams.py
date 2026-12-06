"""Lesson 152's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 152, 'l152-route')
    rows = [[(150, ['Steps 1 to 6', 'measured'], 'purple'), (96, ['Step 7', 'two apps'], 'grey'),
             (94, ['Step 8', 'App A'], 'blue'), (94, ['Step 9', 'one sample'], 'blue'), (94, ['Step 10', 'the history'], 'blue'),
             (96, ['Step 11', 'reprojection'], 'blue')],
            [(102, ['Step 12', '151\'s filter'], 'blue'), (96, ['Step 13', 'the noise'], 'blue'), (88, ['Step 14', 'App B'], 'green'),
             (88, ['Step 15', 'the scene'], 'green'), (88, ['Step 16', 'the tiles'], 'green'), (86, ['Step 17', 'sparks'], 'green'),
             (88, ['Step 18', 'the noise'], 'green')],
            [(86, ['Step 19', 'the rings'], 'green'), (76, ['Step 20', 'run it'], 'grey')]]
    y = 6
    for row in rows:
        x = 10
        for k, (w, text, col) in enumerate(row):
            if k:
                s.arrow(x - 9, y + 22, x - 1, y + 22)
            s.box(x, y, w, 44, text, col, 11, bold_first=True)
            x += w + 10
        y += 50
    return s.html()


def accumulate():
    """Steps 1 and 10: what each frame adds to a pixel's history."""
    s = Svg(760, 250, 'l152-accumulate')
    s.box(10, 14, 200, 64, ['this frame', 'one estimate x', 'noisy: 0.120 off (Step 4)'], 'grey', 12, bold_first=True)
    s.arrow(210, 46, 236, 46)
    s.box(238, 14, 270, 64, ['the mean: toward x by alpha', 'the mean square: toward x x x by alpha', 'the history\'s length: one more'], 'blue', 12, bold_first=True)
    s.arrow(508, 46, 534, 46)
    s.box(536, 14, 214, 64, ['variance, in pass 1', 'square - mean x mean', 'at least 0, over 3 x 3'], 'green', 12, bold_first=True)
    alphas = [(0, '1'), (1, '1/2'), (2, '1/3'), (3, '1/4'), (4, '1/5'), (5, '0.2'), (6, '0.2'), (7, '0.2')]
    for k, (n, a) in enumerate(alphas):
        s.box(10 + k * 92, 104, 84, 44, [f'frame {n}', f'alpha {a}'], 'amber' if n < 5 else 'grey', 11, bold_first=True)
    s.text(10, 184, 'alpha = max(1 / (n + 1), 0.2): a plain average of the first five frames, then each new frame counts 20%,', 12, INK)
    s.text(10, 204, 'so that a history can follow a change. The mean is what the filter smooths; the mean square, with it, is', 12, INK)
    s.text(10, 224, 'how much this pixel\'s estimates scatter: its noise, known per pixel.', 12, INK)
    return s.html()


def guide(name='l152-guide'):
    """Steps 2 and 13: a shadowed pixel and a lit tap, at the same depth."""
    s = Svg(760, 280, name)
    s.box(10, 14, 230, 64, ['this pixel, in the shadow', 'mean c_p, noise sqrt(var_p)'], 'grey', 12, bold_first=True)
    s.box(260, 14, 230, 64, ['a tap on the lit floor', 'mean c_q, the same depth'], 'amber', 12, bold_first=True)
    s.box(510, 14, 240, 64, ['depth weight: 1', 'the floor is flat: no edge'], 'blue', 12, bold_first=True)
    s.box(10, 104, 740, 56, ['the brightness weight: exp(-|c_p - c_q| / (4 x sqrt(var_p) + 1e-4))',
                              'a difference of 4 noises counts 1 / e; of 12, 1 / e^3; the same mean, 1'], 'green', 12, bold_first=True)
    s.text(10, 194, 'Depth cannot see a shadow: the shadow and the lit floor beside it lie at the same depth. Brightness can, if', 12, INK)
    s.text(10, 214, 'the filter knows how much of a difference is only noise: each pixel\'s own variance says so. Each iteration', 12, INK)
    s.text(10, 234, 'also passes on the variance of what it made, the sum of w^2 x var over (the sum of w)^2, so that the next, wider', 12, INK)
    s.text(10, 254, 'iteration compares against the noise that is left, not the noise there was.', 12, INK)
    return s.html()


def denoised(name='l152-denoised'):
    """Steps 5 and 12: App A's frame, its passes and what each panel shows."""
    s = Svg(760, 330, name)
    s.box(10, 14, 220, 76, ['trace.comp', 'one sample: lamp and sky', 'history at last frame\'s pixel', 'average, moments, length'], 'blue', 11, bold_first=True)
    s.arrow(232, 52, 262, 52)
    s.box(264, 14, 236, 76, ['filter.comp, 5 passes', 'Lesson 151\'s: depth, normal', 'plain ping and pong', 'gaps 1, 2, 4, 8, 16'], 'amber', 11, bold_first=True)
    s.arrow(502, 52, 532, 52)
    s.box(534, 14, 216, 76, ['show.comp', 'panels 2 to 5', 'then the blit', 'onto the target'], 'grey', 11, bold_first=True)
    s.box(264, 104, 236, 76, ['filter.comp, 5 more', 'depth, normal and brightness', 'ping and pong, variance', 'carried in alpha'], 'green', 11, bold_first=True)
    s.path('M 382 90 L 382 102')
    s.path('M 500 142 C 520 142 520 70 532 66')
    names = [('1', 'one frame', 'grey'), ('2', 'the average', 'blue'), ('3', '151\'s filter', 'amber'),
             ('4', 'by the noise', 'green'), ('5', 'the history', 'purple')]
    for k, (n, name, col) in enumerate(names):
        s.box(10 + k * 150, 198, 140, 44, [f'panel {n}', name], col, 11, bold_first=True)
    s.text(10, 270, 'Frame f writes part f % 2 of the history, moments, length, depth and normal, and reads part (f + 1) % 2, at', 12, INK)
    s.text(10, 290, 'the pixel where last frame\'s camera put the point. A barrier after every pass: each reads what the last', 12, INK)
    s.text(10, 310, 'one wrote. The two filters read the same average; only the brightness weight tells them apart.', 12, INK)
    return s.html()


def lattice(name='l152-lattice'):
    """Steps 5 and 16: a workgroup at gap 2 takes 8 x 8 pixels 2 apart; its taps fall on its own 12 x 12 lattice."""
    s = Svg(760, 330, name)
    c = 10   # one pixel, drawn
    x0, y0 = 20, 20
    for i in range(28):
        for j in range(28):
            s.rect(x0 + i * c, y0 + j * c, c - 1, c - 1, 'grey', 0)
    for i in range(12):   # the tile's point (i, j) is the pixel (3, 3) + 2 x (i, j)
        for j in range(12):
            core = 2 <= i < 10 and 2 <= j < 10
            s.rect(x0 + (3 + 2 * i) * c, y0 + (3 + 2 * j) * c, c - 1, c - 1, 'blue' if core else 'amber', 0)
    s.text(320, 40, 'A pass with gap 2 (the figure; Step 16 also uses 1, 4, 8 and 16):', 12, INK)
    s.text(320, 64, 'blue: the 8 x 8 pixels one workgroup filters, 2 apart;', 12, INK)
    s.text(320, 88, 'amber: the 2 more on every side its taps reach.', 12, INK)
    s.text(320, 112, 'Every tap of a blue pixel is p + (dx, dy) x gap, dx and dy', 12, INK)
    s.text(320, 136, 'from -2 to 2: always a point of the same 12 x 12 lattice.', 12, INK)
    s.text(320, 168, 'So the workgroup loads those 144 points into shared', 12, INK)
    s.text(320, 192, 'memory once, 64 invocations, k, k + 64 and k + 128;', 12, INK)
    s.text(320, 216, 'then barrier(); then each of the 64 reads its 25 taps', 12, INK)
    s.text(320, 240, 'from shared memory, not from the image.', 12, INK)
    s.text(320, 272, 'Group x takes lattice x % gap and block x / gap:', 12, INK)
    s.text(320, 296, 'pixels lattice + gap x (block x 8 + local).', 12, INK)
    return s.html()


# The second showing of a figure on the page gets ids of its own (an id must be unique in a page).
def guide_again():
    return guide('l152-guide-again')


def denoised_again():
    return denoised('l152-denoised-again')


def lattice_again():
    return lattice('l152-lattice-again')
