"""Lesson 81's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l81-route')
    boxes = [(150, ['Steps 1 to 5', 'queries, measured'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (100, ['Step 7', 'statistics'], 'blue'), (100, ['Step 8', 'the pools'], 'blue'),
             (100, ['Step 9', 'visible?'], 'blue'), (100, ['Step 10', 'record, read'], 'green'), (70, ['Step 11', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def squares():
    """Step 2: the 64 x 64 target and the squares drawn, each in its own query (renders/make.out 3-11)."""
    s = Svg(760, 300, 'l81-squares')
    s.text(20, 18, 'the 64 x 64 target, seen from the front; each draw in its own occlusion query', 12, INK, bold=True)
    x0, y0, k = 20, 34, 3.5          # 1 pixel = 3.5 units
    s.rect(x0, y0, 64 * k, 64 * k, 'grey')
    s.rect(x0, y0, 32 * k, 32 * k, 'green')                       # query 0: in front, depth 0.5
    s.rect(x0 + 32 * k, y0, 16 * k, 32 * k, 'amber')              # query 2: its visible half, depth 0.6
    s.rect(x0 + 40 * k, y0 + 40 * k, 1 * k + 1, 1 * k + 1, 'blue')   # query 5: one pixel
    s.text(x0 + 16 * k, y0 + 16 * k + 4, '1024', 12, INK, 'middle')
    s.text(x0 + 40 * k, y0 + 16 * k + 4, '512', 12, INK, 'middle')
    rows = [('green', 'query 0: a 32 x 32 square at depth 0.5, nothing in front: 1024'),
            ('grey', 'query 1: the same square at 0.7, behind it: 0'),
            ('amber', 'query 2: a square from x 16 to 48 at 0.6: the half not behind query 0, 512'),
            ('amber', 'query 3: the same at 0.55, PRECISE: 512 again, in front of query 2'),
            ('grey', 'query 4: a square past the edge of the target: 0'),
            ('blue', 'query 5: a 1 x 1 square in front: 1; with 4 samples a pixel, 4')]
    for n, (col, text) in enumerate(rows):
        y = 40 + n * 36
        s.rect(270, y, 16, 16, col)
        s.text(294, y + 13, text, 12, INK)
    s.text(20, 292, 'with 4 samples a pixel, every count was 4 times as large: a query counts samples, not pixels', 12, INK)
    return s.html()


def order():
    """Steps 3 and 7: the values of a statistics query, in the order of their bits."""
    s = Svg(760, 222, 'l81-order')
    s.text(20, 18, 'a statistics query asked for 3 statistics writes 3 values, lowest bit first', 12, INK, bold=True)
    # Six of the eleven bits, and a "..." box where bits are left out (3 to 5, 8 and 9), so bit 6 does not read as the
    # next bit after bit 2.
    row = [('bit 0', 'vertices', True), ('bit 1', 'primitives', False), ('bit 2', 'vertex shader', True),
           ('gap', 'bits 3-5'), ('bit 6', 'clipping prims.', False), ('bit 7', 'fragment shader', True),
           ('gap', 'bits 8, 9'), ('bit 10', 'compute', False)]
    x, centre = 10, {}
    for item in row:
        if item[0] == 'gap':
            s.box(x, 34, 56, 44, ['...', item[1]], 'grey', 10, dashed=True)
            x += 56 + 4
            continue
        b, name, asked = item
        s.box(x, 34, 100, 44, [b, name], 'blue' if asked else 'grey', 10, bold_first=True, dashed=not asked)
        centre[b] = x + 50
        x += 100 + 4
    vals = [('value 0', 'vertices'), ('value 1', 'vertex shader'), ('value 2', 'fragment shader')]
    for n, (v, name) in enumerate(vals):
        s.box(20 + n * 160, 120, 150, 44, [v, name], 'green', 12, bold_first=True)
    s.arrow(centre['bit 0'], 79, 95, 119)
    s.arrow(centre['bit 2'], 79, 255, 119)
    s.arrow(centre['bit 7'], 79, 415, 119)
    s.text(20, 192, 'blue: asked for; a statistic\'s value comes after the values of the asked-for bits below it', 12, INK)
    s.text(20, 210, '"...": bits left out of the drawing; none of them was asked for', 12, SOFT)
    return s.html()


def read_words():
    """Step 10: the 64-bit words one vkGetQueryPoolResults gives Read, with WITH_AVAILABILITY and no WAIT, and the
    answer made from them (the tests "A query never begun reads as nothing" and "Compute work is counted too")."""
    s = Svg(760, 262, 'l81-read')
    w, gap = 150, 6

    def words(y, cells):
        x = 20
        for top, bottom, col, dashed in cells:
            s.box(x, y, w, 44, [top, bottom], col, 11, bold_first=True, dashed=dashed)
            x += w + gap

    def answer(x, y, n, text):
        s.line(x, y, x + n * (w + gap) - gap, y)
        s.text(x + (n * (w + gap) - gap) / 2, y + 16, text, 12, INK, 'middle')

    s.text(20, 18, 'an occlusion pool of 2 queries, query 1 never begun: 1 value a query, so 2 words a query', 12, INK,
           bold=True)
    words(28, [('word 0', 'value: 64', 'blue', False), ('word 1', 'availability: not 0', 'green', False),
               ('word 2', 'value: not an answer', 'grey', True), ('word 3', 'availability: 0', 'grey', True)])
    answer(20, 80, 2, 'query 0: its value, 64')
    answer(20 + 2 * (w + gap), 80, 2, 'query 1: nothing')
    s.text(20, 130, 'a statistics pool of 1 query asked for 2 statistics (Step 3\'s dispatch): 3 words a query', 12, INK,
           bold=True)
    words(140, [('word 0', 'vertex shader: 0', 'blue', False), ('word 1', 'compute: 512', 'blue', False),
                ('word 2', 'availability: not 0', 'green', False)])
    answer(20, 192, 3, 'query 0: its two values, 0 and 512')
    s.text(20, 238, 'the stride is the values a query and one more word: the availability Vulkan writes after them', 12,
           INK)
    s.text(20, 256, 'an availability of 0: the query has no answer, and its values are not to be read', 12, SOFT)
    return s.html()


def copy_words():
    """Step 11: the 168-byte buffer of the copy's test: RecordCopyResults(cb, words, 8, 1) of an occlusion pool of 4, then
    RecordCopyResults(cb, words, 56) of a statistics pool of 2 queries, 6 statistics each."""
    s = Svg(760, 250, 'l81-copy')
    gap = 6
    s.text(20, 18, 'occlusion pool, offset 8, firstQuery 1, count to the last: 3 queries, a stride of 16 bytes', 12, INK,
           bold=True)
    x, w = 20, 175
    for top, bottom, col, dashed in [('bytes 0 to 8', 'the fill, kept', 'grey', True),
                                     ('bytes 8 to 24', 'query 1: value, availability', 'blue', False),
                                     ('bytes 24 to 40', 'query 2: value, availability', 'blue', False),
                                     ('bytes 40 to 56', 'query 3: value, availability', 'blue', False)]:
        s.box(x, 28, w, 44, [top, bottom], col, 11, bold_first=True, dashed=dashed)
        x += w + gap
    s.text(20, 104, 'statistics pool, offset 56, every query: 2 queries, a stride of 56 bytes', 12, INK, bold=True)
    x, w = 20, 357
    for top, bottom in [('bytes 56 to 112', 'query 0: 6 values, then availability'),
                        ('bytes 112 to 168', 'query 1: 6 values, then availability')]:
        s.box(x, 114, w, 44, [top, bottom], 'green', 11, bold_first=True)
        x += w + gap
    s.text(20, 190, 'each query: its values, then its availability, 8 bytes each, as Read reads them (Step 10)', 12, INK)
    s.text(20, 208, 'the copy waits on the GPU, so every availability copied is not 0', 12, INK)
    s.text(20, 226, 'query 0 of the occlusion pool is not copied: firstQuery is 1', 12, SOFT)
    return s.html()


def culling():
    """Steps 5 and 9: occlusion culling across frames."""
    return flow('l81-culling', [
        ('start', ['frame N: each object\'s bounding box drawn in a query,', 'depth tested, no colour written']),
        ('do', ['frame N + 1: last frame\'s queries read without waiting']),
        ('if', ['the object\'s query has no answer yet'], ['draw it: visible until shown otherwise'], 'amber', 'exit'),
        ('if', ['fewer samples than the threshold'], ['skip it this frame'], 'grey', 'exit'),
        ('end', ['draw it']),
    ], main_w=430, side_w=250, size=12).html()
