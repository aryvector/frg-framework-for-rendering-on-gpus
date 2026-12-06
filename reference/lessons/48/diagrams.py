"""Lesson 48's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(800, 92, 'l48-route')
    boxes = [(134, ['Steps 1 to 7', 'image types'], 'purple'), (70, ['Step 8', 'the file'], 'grey'),
             (84, ['Step 9', 'mip sizes'], 'blue'), (84, ['Step 10', 'the rules'], 'blue'), (84, ['Step 11', 'info, copy'], 'blue'),
             (84, ['Step 12', 'the view'], 'green'), (90, ['Steps 13, 14', 'upload, mips'], 'green'), (70, ['Step 15', 'run'], 'green')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k: s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def kinds():
    """Step 1: the shapes an image can have."""
    s = Svg(760, 250, 'l48-kinds')
    s.text(20, 22, 'one image, five shapes: what x, y, z and the layer number mean', 13, INK, bold=True)
    # 1D: a row
    for i in range(6):
        s.rect(20 + i * 18, 70, 18, 18, 'blue', rx=0)
    s.text(20, 120, '1D', 12, INK, bold=True)
    s.text(20, 136, 'x only: a row', 11, SOFT)
    # 2D array: a stack of squares
    for k in range(3):
        s.rect(170 + k * 10, 50 + k * 10, 64, 64, 'green', rx=0)
    s.text(170, 150, '2D, and 2D array', 12, INK, bold=True)
    s.text(170, 166, 'x, y; and a layer: separate', 11, SOFT)
    s.text(170, 182, 'pictures of one size', 11, SOFT)
    # 3D: a block of slices that touch
    for k in range(4):
        s.rect(370 + k * 6, 50 + k * 6, 64, 64, 'amber', rx=0)
    s.text(370, 150, '3D', 12, INK, bold=True)
    s.text(370, 166, 'x, y, z: slices of one', 11, SOFT)
    s.text(370, 182, 'volume, filtered across', 11, SOFT)
    # cube: a cross of six faces
    x0, y0, f = 540, 44, 24
    for (cx, cy) in ((1, 0), (0, 1), (1, 1), (2, 1), (3, 1), (1, 2)):
        s.rect(x0 + cx * f, y0 + cy * f, f, f, 'purple', rx=0)
    s.text(540, 150, 'cube, and cube array', 12, INK, bold=True)
    s.text(540, 166, 'six layers made one, read by', 11, SOFT)
    s.text(540, 182, 'a direction; arrays: by cube too', 11, SOFT)
    s.text(20, 222, 'An array\'s layers are never mixed by filtering; a 3D image\'s slices are (Step 3). The limits of the course\'s', 12, INK)
    s.text(20, 240, 'GPU: 16384 texels for 1D and 2D, 4096 for 3D, 32768 for a cube\'s side, 2048 layers.', 12, INK)
    return s.html()


def between():
    """Step 3: a coordinate between two layers, and between two slices."""
    s = Svg(760, 236, 'l48-between')
    s.text(20, 22, 'between two layers the layer number is rounded; between two slices the values are blended', 13, INK, bold=True)
    s.text(20, 56, '2D array, layer coordinate', 12, INK, bold=True)
    x0, w = 40, 160
    for i, v in enumerate((20, 80, 140, 200)):
        s.box(x0 + i * w, 70, w - 20, 40, [f'layer {i}: {v}'], 'green', 12)
    for z, got in ((1.4, 80), (1.5, 140), (1.6, 140), (2.5, 140)):
        x = x0 + z * w + (w - 20) / 2
        s.parts.append(f'<line x1="{x:.1f}" y1="112" x2="{x:.1f}" y2="124" stroke="{INK}" stroke-width="1.5"/>')
    s.text(20, 142, '1.4 gives 80; 1.5, 1.6 and 2.5 give 140: the nearest layer, a half to the even one (1.5 and 2.5 both to 2)', 11, INK)
    s.text(20, 176, '3D image, depth coordinate', 12, INK, bold=True)
    for i, v in enumerate((20, 80, 140, 200)):
        s.box(x0 + i * w, 186, w - 20, 30, [f'slice {i}: {v}'], 'amber', 12)
    s.text(20, 232, 'depth 0.5 is half way between slices 1 and 2: 110; depth 0.4375 is a quarter of the way: 95 (linear filtering)', 11, INK)
    return s.html()


def views():
    """Step 5: one image, several views."""
    s = Svg(760, 230, 'l48-views')
    s.text(20, 22, 'one image of 12 cube-compatible layers, four views of it, each its own VkImageView', 13, INK, bold=True)
    x0, y0, w = 20, 44, 52
    for i in range(12):
        s.box(x0 + i * (w + 8), y0, w, 34, [str(i)], 'purple' if i < 6 else 'blue', 12)
    def bar(first, count, y, label, col):
        x1 = x0 + first * (w + 8)
        x2 = x0 + (first + count - 1) * (w + 8) + w
        s.rect(x1, y, x2 - x1, 26, col, rx=4)
        s.text((x1 + x2) / 2, y + 17, label, 11, INK, 'middle')
    bar(0, 12, 92, 'CUBE_ARRAY, layers 0 to 11: two cubes', 'grey')
    bar(0, 6, 126, 'CUBE, layers 0 to 5', 'purple')
    bar(6, 6, 126, 'CUBE, layers 6 to 11', 'blue')
    bar(4, 1, 160, '2D: 4', 'green')
    s.text(20, 206, 'A 2D view of one face is an attachment to draw that face into. The image is made once; each view only says', 12, INK)
    s.text(20, 224, 'which layers, which levels, and as what type to see them.', 12, INK)
    return s.html()


def copy():
    """Step 7: a tightly packed buffer and the region that copies one level."""
    s = Svg(760, 200, 'l48-copy')
    s.text(20, 22, 'MakeBufferImageCopy(desc, level 0, layers 2 and 3): one region, the level\'s whole extent', 13, INK, bold=True)
    x0 = 20
    for i, lab in enumerate(['layer 2, row 0', 'row 1', 'layer 3, row 0', 'row 1']):
        s.box(x0 + i * 140, 50, 132, 34, [lab], 'green' if i < 2 else 'blue', 11)
    s.text(x0, 104, 'the buffer, from bufferOffset: each row as wide as the level, then the next row, then the next layer', 11, INK)
    s.box(20, 124, 720, 56, ['imageSubresource = {aspect, mipLevel 0, baseArrayLayer 2, layerCount 2}',
                             'imageExtent = MipExtent(ExtentOf(desc), 0); bufferRowLength = bufferImageHeight = 0: packed'], 'grey', 11)
    return s.html()


def problems_flow():
    """Step 10: ImageViewProblems, the rules in order."""
    return flow('l48-problems', [
        ('start', ['ImageViewProblems(image, view, enabled)']),
        ('do', ['the type: compatible with the image type? (01021)', 'a cube: CUBE_COMPATIBLE (01003), and for arrays imageCubeArray (01004)',
                'a 2D view of a 3D image: 2D_ARRAY_COMPATIBLE (06728, 06723)']),
        ('do', ['the levels: the first (01478), a count of 0 (01720),', 'the last (01718); a 2D view of a 3D image: levelCount 1 (04970)']),
        ('do', ['the layers, or the slices at the first level:', 'the first (06724, 02724), the last (06725, 02725)']),
        ('do', ['how many each type sees: 1D, 2D, 3D one (04973, 04974);', 'CUBE 6 (02960, 02962); CUBE_ARRAY 6 n (02961, 02963)']),
        ('do', ['samples: 2D or 2D_ARRAY only (04972)', 'another format: MUTABLE_FORMAT (12397)']),
        ('end', ['every rule broken, in this order']),
    ], main_w=520, side_w=200, size=12).html()


def mipchain():
    """Step 14: RecordMipChain, level by level."""
    return flow('l48-mipchain', [
        ('start', ['every level in TRANSFER_DST; level 0 holds the picture', '(RecordBufferToImage, final layout TRANSFER_DST)']),
        ('do', ['for each level i from 1:', 'level i-1 from TRANSFER_DST to TRANSFER_SRC (one level, every layer)']),
        ('do', ['blit level i-1 into level i: MipExtent of each,', 'every layer, VK_FILTER_LINEAR (each texel the average of four)']),
        ('do', ['level i-1 from TRANSFER_SRC to the final layout:', 'it is finished, and never touched again']),
        ('end', ['after the loop: the last level, only ever written, from TRANSFER_DST', 'to the final layout (none when that is TRANSFER_DST)']),
    ], main_w=520, side_w=200, size=12).html()

