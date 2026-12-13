"""Lesson 73's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l73-route')
    boxes = [(136, ['Steps 1 to 7', 'tiles and rules'], 'purple'), (70, ['Step 8', 'the file'], 'grey'),
             (84, ['Step 9', 'tiles'], 'blue'), (84, ['Step 10', 'binds'], 'blue'), (84, ['Step 11', 'the rules'], 'blue'),
             (84, ['Step 12', 'the device'], 'green'), (84, ['Step 13', 'bind'], 'green'), (72, ['Step 14', 'tests'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 6, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 7
    return s.html()


def tiles():
    """Step 3: level 0 of the 1000 x 600 image as 8 x 5 tiles of 128 x 128 (the tile: renders/make.out 12), two of them
    bound as an example."""
    s = Svg(760, 330, 'l73-tiles')
    k = 0.42                      # pixels a texel
    x0, y0 = 30, 34
    s.text(x0, 20, 'level 0, 1000 x 600 texels: 8 x 5 tiles of 128 x 128 (drawn at 0.42 of a pixel a texel)', 12, INK, bold=True)
    for ty in range(5):
        for tx in range(8):
            w = min(128, 1000 - tx * 128)
            h = min(128, 600 - ty * 128)
            col, label = 'grey', ''
            if (tx, ty) == (0, 0):
                col, label = 'red', 'bound'
            elif (tx, ty) == (7, 4):
                col, label = 'green', 'bound'
            s.rect(x0 + tx * 128 * k, y0 + ty * 128 * k, w * k, h * k, col)
            if label:
                s.text(x0 + tx * 128 * k + w * k / 2, y0 + ty * 128 * k + h * k / 2 + 4, label, 11, INK, 'middle')
    right = x0 + 1000 * k + 20
    s.text(right, y0 + 14, 'say two tiles are bound:', 12, INK)
    s.text(right, y0 + 30, 'tile (0, 0): 128 x 128, its own page', 12, INK)
    s.text(right, y0 + 50, 'tile (7, 4): 104 x 88, the rest of', 12, INK)
    s.text(right, y0 + 66, 'the level; still a whole page', 12, INK)
    s.text(right, y0 + 92, 'the other 38: no memory at all', 12, INK)
    s.text(right, y0 + 118, 'the last column is 104 wide,', 12, INK)
    s.text(right, y0 + 134, 'the last row 88 high', 12, INK)
    s.text(x0, 300, 'the image is 1000 x 600 from the start; memory exists only where a tile is bound', 12, INK)
    s.text(x0, 318, '63 tiles in all its levels with no mip tail, 64 KiB a page: 4128768 bytes if every one were bound', 12, SOFT)
    return s.html()


def _pages(name, tiles, caption):
    """Tiles that point at pages of one VkDeviceMemory, or at none."""
    rows = max(len(tiles), 2)
    height = 30 + rows * 52 + 30
    s = Svg(760, height, name)
    s.text(20, 18, 'the image\'s tiles', 12, INK, bold=True)
    s.text(470, 18, 'one VkDeviceMemory, in pages of 64 KiB', 12, INK, bold=True)
    for k, (tile, col, page) in enumerate(tiles):
        y = 30 + k * 52
        s.box(20, y, 140, 40, [tile], col, 12)
        if page is None:
            s.text(180, y + 25, 'unbound: no page (memory VK_NULL_HANDLE)', 12, SOFT)
        else:
            s.arrow(162, y + 20, 468, 50 + page * 52)
    for p in range(2):
        s.box(470, 30 + p * 52, 150, 40, [f'page {p}, at {p * 65536}'], 'green', 12)
    s.text(20, height - 12, caption, 12, INK)
    return s.html()


def pages():
    """Step 1: one tile, one page; a tile with no page."""
    return _pages('l73-pages', [('tile (0, 0)', 'blue', 0), ('tile (1, 0)', 'blue', 1), ('tile (2, 0)', 'grey', None)],
                  'one tile, one page: tiles (0, 0) and (1, 0) each have a page of their own; tile (2, 0) has none')


def aliased():
    """Step 5: two tiles bound to one page."""
    return _pages('l73-aliased', [('tile (0, 0)', 'blue', 0), ('tile (1, 0)', 'amber', 1), ('tile (2, 0)', 'amber', 1)],
                  'tiles (1, 0) and (2, 0) on one page: the same texels only with the aliasing feature and flag')


def rules():
    """Steps 6 and 7: the rules of a tile's bind, the VUID of each (or none), and which code keeps it."""
    s = Svg(760, 330, 'l73-rules')
    rows = [('offset a multiple of the tile', '01107, 01109', 'MakeTileBind'),
            ('extent a multiple of the tile, or reaching the edge', '01108, 01110', 'MakeTileBind'),
            ('the level exists', '01722', 'ValidateTileBindings'),
            ('memoryOffset a multiple of the page', '01105', 'ValidateTileBindings'),
            ('the tile inside its level', 'none', 'ValidateTileBindings'),
            ('the whole page inside the memory', 'none for a tile', 'ValidateTileBindings'),
            ('a tile bound once in a batch (vkQueueBindSparse)', 'none', 'ValidateTileBindings'),
            ('two tiles on one page only if aliased (Step 5)', 'none', 'ValidateTileBindings')]
    s.text(20, 18, 'the rule', 12, INK, bold=True)
    s.text(400, 18, 'VUID', 12, INK, bold=True)
    s.text(540, 18, 'kept by', 12, INK, bold=True)
    for k, (rule, vuid, who) in enumerate(rows):
        y = 28 + k * 32
        s.text(20, y + 18, rule, 12, INK)
        s.text(400, y + 18, vuid, 12, INK if vuid.startswith('0') else SOFT)
        s.box(540, y, 190, 26, [who], 'blue' if who == 'MakeTileBind' else 'green', 12)
    s.text(20, 314, 'ValidateTileBindings checks its rules before the bind, naming the tile, with or without the layer', 12, INK)
    return s.html()
