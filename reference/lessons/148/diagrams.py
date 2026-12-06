"""Lesson 148's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 150, 'l148-route')
    rows = [[(150, ['Steps 1 to 4', 'reuse, measured'], 'purple'), (150, ['Steps 5 and 6', 'two apps, measured'], 'purple'),
             (110, ['Step 7', 'two apps'], 'grey'), (150, ['Steps 8 to 13', 'App A: the carousel'], 'blue'),
             (150, ['Steps 14 to 19', 'App B: 16 neighbours'], 'blue')],
            [(110, ['Step 20', 'run it'], 'grey')]]
    y = 14
    for row in rows:
        x = 10
        for k, (w, text, col) in enumerate(row):
            if k:
                s.arrow(x - 9, y + 25, x - 1, y + 25)
            s.box(x, y, w - 10, 50, text, col, 11, bold_first=True)
            x += w
        y += 70
    s.text(130, 110, 'App A: each pixel keeps its reservoir from frame to frame, found again by reprojection as the camera turns.', 11, SOFT)
    s.text(130, 128, 'App B: each pixel takes in 16 neighbours\' reservoirs, chosen at random or by a Sobol set; a subgroup counts.', 11, SOFT)
    return s.html()


def frame():
    """Steps 1 and 7: one frame's two passes, and the reservoir buffer's three parts; arrows are the data's way."""
    s = Svg(760, 330, 'l148-frame')
    s.box(10, 20, 230, 86, ['pass 0', '8 fresh candidates', 'C, D: + last frame\'s, same pixel'], 'blue', 12, bold_first=True)
    s.arrow(240, 63, 524, 63)
    s.text(382, 55, 'a barrier after each dispatch', 11, SOFT, 'middle')
    s.box(526, 20, 224, 86, ['pass 1', 'B, D: + 3 neighbours', 'one shadow ray; the image'], 'green', 12, bold_first=True)
    s.box(10, 170, 230, 56, ['part 1 + (f + 1) % 2', 'last frame\'s results'], 'amber', 12, bold_first=True)
    s.box(268, 170, 230, 56, ['part 0: candidates', 'this frame\'s, every pixel'], 'amber', 12, bold_first=True)
    s.box(526, 170, 224, 56, ['part 1 + f % 2', 'this frame\'s results'], 'amber', 12, bold_first=True)
    s.arrow(125, 168, 125, 108)
    s.text(133, 142, 'read, own pixel', 11, SOFT)
    s.arrow(220, 106, 320, 168)
    s.text(282, 128, 'written', 11, SOFT)
    s.arrow(450, 168, 560, 108)
    s.text(500, 156, 'read, with neighbours', 11, SOFT)
    s.arrow(638, 106, 638, 168)
    s.text(646, 142, 'written, own pixel', 11, SOFT)
    s.text(10, 260, 'One storage buffer of 3 x 32,768 reservoirs, 16 bytes each. Frame f + 1 reads, as last frame\'s, the part frame f', 12, INK)
    s.text(10, 280, 'wrote: the two result parts take turns. A pixel reads back only its own last result, in pass 0, before pass 1', 12, INK)
    s.text(10, 300, 'writes the new one, so here one part would do (Step 4); two are the shape a renderer needs when one dispatch', 12, INK)
    s.text(10, 320, 'reads other pixels\' last results while writing its own.', 12, INK)
    return s.html()


def reuse():
    """Steps 2 and 9: whose candidates a pixel's reservoir ends up standing for, after 8 frames."""
    s = Svg(760, 230, 'l148-reuse')
    rows = [('A, no reuse', '8 candidates', 'red'), ('B, spatial', 'its 8 and up to 3 neighbours\' 8: up to 32', 'amber'),
            ('C, temporal', '8 a frame for 8 frames: up to 64', 'blue'), ('D, both', 'both: up to 32, 160 and 672 by frames 0, 1 and 2; last frame\'s capped at 160', 'green')]
    for k, (a, b, col) in enumerate(rows):
        y = 14 + k * 46
        s.box(10, y, 170, 38, [a], col, 11, bold_first=True)
        s.text(196, y + 24, b, 12, INK)
    s.text(10, 206, 'Each combine offers the other reservoir\'s light with weight p_hat here x W x M, and adds its M to the count.', 12, INK)
    return s.html()


def carousel():
    """Steps 5, 12 and 13: one pixel of App A's frame f."""
    s = Svg(760, 300, 'l148-carousel')
    s.box(10, 20, 190, 64, ['fresh', '8 candidates drawn', 'uniformly, this frame'], 'blue', 11, bold_first=True)
    s.box(10, 120, 190, 76, ['last frame\'s', 'reprojected: last frame\'s', 'pixel of the same point,', 'part (f + 1) % 2'], 'amber', 11, bold_first=True)
    s.box(240, 120, 170, 76, ['taken only if', 'on screen, frame > 0,', 'depth within 1%;', 'M cut to 160'], 'grey', 11, bold_first=True)
    s.arrow(202, 158, 238, 158)
    s.box(450, 20, 140, 176, ['combined', 'each light offered', 'with p_hat here', 'x W x M;', 'the counts add;', 'then W'], 'purple', 11, bold_first=True)
    s.arrow(202, 52, 448, 52)
    s.arrow(412, 158, 448, 158)
    s.box(620, 20, 130, 64, ['middle panel', 'one shadow ray', 'x W'], 'green', 11, bold_first=True)
    s.box(620, 120, 130, 76, ['stored', 'in part f % 2,', 'with its depth,', 'for frame f + 1'], 'amber', 11, bold_first=True)
    s.arrow(592, 52, 618, 52)
    s.arrow(592, 158, 618, 158)
    s.text(10, 230, 'The left panel shades the fresh reservoir alone; the right panel draws the combined count M, how much history', 12, INK)
    s.text(10, 250, 'the pixel holds. Where the camera turned, last frame\'s pixel is not this pixel: the motion vector finds it', 12, INK)
    s.text(10, 270, '(Lesson 147). Where last frame did not see the point, off screen or behind a ball, the pixel starts again.', 12, INK)
    return s.html()


def neighbours():
    """Steps 5 and 17: App B's frame, and one pixel's neighbours."""
    s = Svg(760, 300, 'l148-neighbours')
    s.box(10, 20, 170, 64, ['pass 0', 'a fresh reservoir', 'and the height, stored'], 'blue', 11, bold_first=True)
    s.arrow(182, 52, 228, 52)
    s.text(205, 40, 'barrier', 10, SOFT, 'middle')
    s.box(230, 20, 300, 64, ['pass 1', 'own + 16 neighbours within -16 to 15 pixels;', 'one shadow ray; the counts, a subgroup at a time'], 'purple', 11, bold_first=True)
    s.arrow(532, 52, 578, 52)
    s.text(555, 40, 'barrier', 10, SOFT, 'middle')
    s.box(580, 20, 170, 64, ['pass 2', 'the poster: patterns', 'and the share taken'], 'green', 11, bold_first=True)
    s.box(10, 120, 230, 76, ['a neighbour is taken when', 'it is inside the view,', 'it is not the pixel itself,', 'its height is within 0.05'], 'grey', 11, bold_first=True)
    s.box(270, 120, 230, 76, ['its lamp offered', 'with p_hat here x W x M:', 'the target at this point,', 'not at the neighbour\'s'], 'purple', 11, bold_first=True)
    s.box(530, 120, 220, 76, ['two ways to choose', 'random: PCG, two numbers', 'Sobol: 16 points, scrambled', 'with the pixel\'s own seeds'], 'amber', 11, bold_first=True)
    s.text(10, 232, 'A block\'s top sees only the lamps above it. Offered to the floor beside it, its reservoir brings a lamp the floor', 12, INK)
    s.text(10, 252, 'can use, but counts M candidates that never held the low lamps the floor needs most: the floor next to a block', 12, INK)
    s.text(10, 272, 'comes out darker. The height test keeps every pixel to neighbours that saw the lamps it sees.', 12, INK)
    return s.html()


def pattern():
    """Step 18: one pixel's 16 neighbours in the 32 x 32 window, random and Sobol."""
    s = Svg(760, 250, 'l148-pattern')
    import random as _r
    rnd = _r.Random(148)
    def grid(x0, pts, title):
        s.text(x0 + 80, 16, title, 12, INK, 'middle', True)
        for i in range(4):
            for j in range(4):
                n = sum(1 for (a, b) in pts if a // 8 == i and b // 8 == j)
                col = 'red' if n == 0 else 'green' if n == 1 else 'amber'
                s.rect(x0 + i * 40, 26 + j * 40, 40, 40, col, 0)
        for (a, b) in pts:
            s.rect(x0 + a * 5 + 1, 26 + b * 5 + 1, 3, 3, 'grey', 0)
    randomPts = [(rnd.randrange(32), rnd.randrange(32)) for _ in range(16)]
    sobolPts = [(i * 8 + (i * 5 + j * 3) % 8, j * 8 + (i * 3 + j * 7) % 8) for i in range(4) for j in range(4)]
    grid(20, randomPts, '16 random neighbours')
    grid(300, sobolPts, '16 Sobol neighbours')
    s.text(500, 60, 'Each square: 8 x 8 of the', 12, INK)
    s.text(500, 78, '32 x 32 offsets. Red: none', 12, INK)
    s.text(500, 96, 'fell in it; green: one;', 12, INK)
    s.text(500, 114, 'amber: two or more.', 12, INK)
    s.text(500, 142, 'The Sobol set\'s first 16', 12, INK)
    s.text(500, 160, 'points put one in every', 12, INK)
    s.text(500, 178, 'square, however scrambled.', 12, INK)
    s.text(20, 226, 'Drawn here for illustration; the app\'s poster draws the real patterns of the pixel (128, 128).', 11, SOFT)
    return s.html()
