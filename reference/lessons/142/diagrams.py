"""Lesson 142's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l142-route')
    boxes = [(130, ['Steps 1 to 7', 'where a path ends'], 'purple'), (70, ['Step 8', 'two apps'], 'grey'),
             (150, ['Steps 9 to 14', 'A: a mirror box'], 'blue'), (150, ['Steps 15 to 19', 'B: a variance poster'], 'green'),
             (70, ['Step 20', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def walls():
    """Steps 1 and 8: what each wall a path reaches adds, 0.1 x 0.8^k, and what a limit of 4 bounces leaves out."""
    s = Svg(760, 250, 'l142-walls')
    s.text(20, 18, 'what the k-th wall a path reaches adds: 0.1 x 0.8^k, k from 0', 12, INK, bold=True)
    x0, y0, h = 60, 180, 1400
    for k in range(0, 21):
        v = 0.1 * 0.8 ** k
        col = 'blue' if k <= 4 else 'red'
        s.rect(x0 + k * 32, y0 - v * h, 24, v * h, col, 2)
        s.text(x0 + k * 32 + 12, y0 + 14, str(k), 10, SOFT, 'middle')
    s.line(x0 - 4, y0, x0 + 21 * 32, y0, col=SOFT)
    s.text(x0 + 5 * 32 + 4, 60, 'band A stops after the wall at k = 4: the blue bars, 0.336', 11, BLUE)
    s.text(x0 + 5 * 32 + 4, 76, 'the red bars, and the ones past 20, never counted: 0.164, a third of 0.5', 11, RED)
    s.text(20, 212, 'Every path in this box brings back the same light, so band A is not noisy: every pixel is 0.336, and wrong.', 12, INK)
    s.text(20, 232, 'Band B stops after k = 64: right to six digits, but 65 rays for every path.', 12, INK)
    return s.html()


def roulette():
    """Steps 2 and 9: the roulette at each wall past the sure ones, and why the average stays right."""
    s = Svg(760, 250, 'l142-roulette')
    s.box(10, 30, 222, 60, ['at a wall', 'its light added, throughput x 0.8'], 'grey', 12, bold_first=True)
    s.arrow(232, 60, 248, 60)
    s.box(250, 30, 170, 60, ['a random u', 'u >= 0.8?'], 'amber', 12, bold_first=True)
    s.arrow(420, 50, 478, 30)
    s.arrow(420, 70, 478, 100)
    s.box(480, 6, 270, 50, ['yes, chance 0.2: the path ends', 'nothing more from it'], 'red', 12, bold_first=True)
    s.box(480, 76, 270, 50, ['no, chance 0.8: the path goes on', 'throughput / 0.8, then the next ray'], 'green', 12, bold_first=True)
    s.text(10, 160, 'What comes after this wall, X on average, is now worth 0 with chance 0.2 and X / 0.8 with chance 0.8:', 12, INK)
    s.text(10, 180, '0.2 x 0 + 0.8 x X / 0.8 = X. The average is unchanged, so no limit and no bias; the price is noise,', 12, INK)
    s.text(10, 200, 'because each path now brings back 0 or more than its share. Divided by 0.2 instead, survivors carry 4 times', 12, INK)
    s.text(10, 220, 'too much; not divided at all, the ones that ended are never made up for.', 12, INK)
    return s.html()


def sure():
    """Step 4: sure bounces before the roulette, measured: spread and rays a path."""
    s = Svg(760, 230, 'l142-sure')
    rows = [('0 sure bounces, band C', '0.1119', '5.02', 0.0629, 'red'), ('1 sure bounce', '0.0899', '6.00', 0.0485, 'amber'),
            ('3 sure bounces, band D', '0.0568', '7.99', 0.0258, 'green'), ('8 sure bounces', '0.0190', '13.00', 0.0047, 'blue')]
    s.text(20, 18, 'band D with more and more sure bounces: spread at 16 paths, rays a path, and rays x spread squared', 12, INK, bold=True)
    for k, (name, spread, rays, cost, col) in enumerate(rows):
        y = 34 + k * 38
        s.text(20, y + 20, name, 11, INK, bold=True)
        s.text(220, y + 20, f'spread {spread}', 11, INK)
        s.text(330, y + 20, f'{rays} rays', 11, INK)
        s.rect(430, y + 6, cost / 0.0629 * 260, 20, col, 2)
        s.text(430 + cost / 0.0629 * 260 + 8, y + 20, f'{cost:.4f}', 11, SOFT)
    s.text(20, 206, 'Rays x spread squared is what a target noise costs: lower is cheaper. Here every sure bounce pays,', 12, INK)
    s.text(20, 224, 'because in this box nothing but the roulette makes noise: band B, stopped at 64, no roulette, has none.', 12, INK)
    return s.html()


def box():
    """Steps 7 and 10: App A's box, its faces in the order the shader reads their normals, colours and roughness."""
    s = Svg(760, 200, 'l142-box')
    faces = [('floor', 'y = -1', '(0, 1, 0)', 'rough, 0.4'), ('ceiling', 'y = 1', '(0, -1, 0)', 'mirror, 0.06'),
             ('left', 'x = -1', '(1, 0, 0)', 'gold mirror'), ('right', 'x = 1', '(-1, 0, 0)', 'blue mirror'),
             ('back', 'z = -1', '(0, 0, 1)', 'mirror, 0.06'), ('front', 'z = 1', '(0, 0, -1)', 'mirror, 0.06')]
    for k, (name, plane, normal, kind) in enumerate(faces):
        x = 10 + k * 125
        s.box(x, 14, 115, 104, [name, plane, f'triangles {2 * k}, {2 * k + 1}', f'normal {normal}', kind], 'blue', 11,
              bold_first=True)
    s.text(10, 144, 'The shader finds a hit\'s face as its primitive index over 2, and takes that face\'s normal, pointing into the box,', 12, INK)
    s.text(10, 164, 'its colour and its roughness from its own tables, in this order. With the floor and the ceiling swapped in', 12, INK)
    s.text(10, 184, 'the corners, the rough metal is the ceiling\'s and the floor is a sharp mirror (Step 7, run a19).', 12, INK)
    return s.html()


def poster():
    """Steps 5 and 15: App B's poster, 512 by 320: four bands, each estimates, standard errors and a bar."""
    s = Svg(760, 300, 'l142-poster')
    names = [('A', 'stop after 4'), ('B', 'stop after 64'), ('C', 'roulette'), ('D', '3 sure, roulette')]
    x0, y0, w, h = 120, 20, 150, 60
    for k, (band, how) in enumerate(names):
        x = x0 + k * w
        s.box(x, y0, w - 6, h, [f'band {band}', how, 'mean of 16 paths'], 'blue', 11, bold_first=True)
        s.box(x, y0 + h + 6, w - 6, h, ['standard error', 'of that mean, x 4'], 'green', 11, bold_first=True)
        s.box(x, y0 + 2 * h + 12, w - 6, 34, ['its time on the GPU'], 'amber', 11)
    s.text(10, y0 + 34, 'rows 0 to 127', 11, SOFT)
    s.text(10, y0 + h + 40, 'rows 128 to 255', 11, SOFT)
    s.text(10, y0 + 2 * h + 33, 'rows 256 to 319', 11, SOFT)
    s.text(10, 230, 'Every pixel of the top row is worth 0.5, except in band A (0.336); band B, stopped at 64, is 0.4999997.', 12, INK)
    s.text(10, 250, 'The middle row is each pixel\'s own estimate of its error, from its own 16 paths (Lesson 136); the bottom', 12, INK)
    s.text(10, 270, 'row, each band\'s time on the GPU as a share of the longest band\'s, from the timestamps of Lesson 80.', 12, INK)
    return s.html()
