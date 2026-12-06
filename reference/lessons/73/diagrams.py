"""Lesson 73's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l73-route')
    boxes = [(136, ['Steps 1 to 7', 'sparse, measured'], 'purple'), (70, ['Step 8', 'the file'], 'grey'),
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
    """Steps 3 and 4: level 0 of the 1000 x 600 image as 8 x 5 tiles of 128 x 128 (renders/make.out 18, 30-36)."""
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
    s.text(right, y0 + 14, 'tile (0, 0): 128 x 128, its own page', 12, INK)
    s.text(right, y0 + 34, 'tile (7, 4): 104 x 88, the rest of', 12, INK)
    s.text(right, y0 + 50, 'the level; still a whole page', 12, INK)
    s.text(right, y0 + 76, 'the other 38: no memory at all', 12, INK)
    s.text(right, y0 + 102, 'the last column is 104 wide,', 12, INK)
    s.text(right, y0 + 118, 'the last row 88 high', 12, INK)
    s.text(x0, 300, 'the image is 1000 x 600 from the start; memory exists only where a tile is bound', 12, INK)
    s.text(x0, 318, '63 tiles in all its levels on this GPU, 64 KiB a page: 4128768 bytes if every one were bound', 12, SOFT)
    return s.html()


def pages():
    """Steps 1, 5 and 6: tiles point at pages of memory, or at none (renders/make.out 40-55)."""
    s = Svg(760, 250, 'l73-pages')
    s.text(20, 18, 'the image\'s tiles', 12, INK, bold=True)
    s.text(470, 18, 'one VkDeviceMemory, in pages of 64 KiB', 12, INK, bold=True)
    tiles = [('tile (0, 0)', 'blue', 0), ('tile (1, 0)', 'amber', 1), ('tile (2, 0)', 'amber', 1), ('tile (3, 0)', 'grey', None)]
    for k, (name, col, page) in enumerate(tiles):
        y = 30 + k * 52
        s.box(20, y, 140, 40, [name], col, 12)
        if page is None:
            s.text(180, y + 25, 'unbound: no page (memory VK_NULL_HANDLE)', 12, SOFT)
        else:
            s.arrow(162, y + 20, 468, 50 + page * 52)
    for p in range(3):
        s.box(470, 30 + p * 52, 150, 40, [f'page {p}, at {p * 65536}'], 'green' if p < 2 else 'grey', 12)
    s.text(20, 238, 'tiles (1, 0) and (2, 0) on one page: a write to one is a write to the other (measured)', 12, INK)
    return s.html()


def rules():
    """Steps 5 to 7: what a tile's bind must keep to, and what the layer said when it was broken (renders/make.out
    40-80; 9c is the whole tile at the edge, which keeps to the rules)."""
    s = Svg(760, 370, 'l73-rules')
    rows = [('offset a multiple of the tile (9d)', '01107', 'reported'),
            ('extent a multiple of the tile, or reaching the edge (9e)', '01108', 'reported'),
            ('a whole tile at the edge: a multiple, so allowed (9c)', '01108', 'kept: nothing to say'),
            ('the tile inside the level (the offset\'s description, 9b)', '', 'nothing said'),
            ('memoryOffset a multiple of the page (9a)', '01105', 'reported'),
            ('the page starts inside the memory (an opaque bind\'s, 9f)', '01101', 'reported'),
            ('the whole page inside the memory (9g)', '', 'nothing said'),
            ('a tile bound once in a batch (vkQueueBindSparse, 9h)', '', 'nothing said'),
            ('two tiles on one page only if aliased (the framework\'s, 6-8)', '', 'nothing said')]
    s.text(20, 18, 'the rule', 12, INK, bold=True)
    s.text(470, 18, 'VUID', 12, INK, bold=True)
    s.text(560, 18, 'the layer 1.4.357', 12, INK, bold=True)
    for k, (rule, vuid, said) in enumerate(rows):
        y = 28 + k * 32
        s.text(20, y + 18, rule, 12, INK)
        s.text(470, y + 18, vuid or '-', 12, INK)
        s.box(560, y, 170, 26, [said], {'reported': 'green', 'nothing said': 'red'}.get(said, 'grey'), 12)
    s.text(20, 336, 'ValidateTileBindings checks the four the layer said nothing of, 01105, the page that starts at the', 12, INK)
    s.text(20, 354, 'end of the memory (9f), and the level (01722, the tail); MakeTileBind makes offset and extent right', 12, INK)
    return s.html()


def bind_flow():
    """Step 13: BindSparse."""
    return flow('l73-bind', [
        ('if', ['both lists are empty'], ['success: nothing to bind'], 'grey', 'exit'),
        ('if', ['the queue\'s family cannot bind sparse memory'], ['FeatureUnsupported'], 'red', 'exit'),
        ('do', ['one bind info, one batch: the tiles as image binds,', 'the mip tail as opaque binds; an empty list left out']),
        ('do', ['a fence (VulkanCallFailed if it cannot be made);', 'bind on the device\'s queue with it; if the bind was', 'accepted, wait for the fence, 5 seconds at most']),
        ('if', ['the wait timed out:', 'the fence was not signalled in time'], ['vkQueueWaitIdle: the fence', 'may still be in use'],
         'amber', 'join'),
        ('end', ['the fence destroyed after the wait: done when it returns,', 'or Timeout, or the Vulkan error']),
    ], main_w=430, side_w=230, size=12).html()
