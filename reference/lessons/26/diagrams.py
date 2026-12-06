"""Lesson 26's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#A0AEC0', '#C53030'


def route():
    s = Svg(760, 92, 'l26-route')
    boxes = [(['Steps 1 to 11', 'rules, measured'], 'purple', 108), (['Steps 12 to 15', 'aspects, barriers'], 'blue', 112),
             (['Steps 16 to 18', 'describing'], 'blue', 96), (['Steps 19, 20', 'real images'], 'blue', 88),
             (['Steps 21 to 24', 'feature, samplers'], 'blue', 112), (['Steps 25, 26', 'barrier, read-back'], 'blue', 116),
             (['Step 27', 'all pass'], 'green', 64)]
    x = 10
    for i, (lines, col, w) in enumerate(boxes):
        s.box(x, 22, w, 50, lines, col, 11, bold_first=True)
        if i + 1 < len(boxes):
            s.arrow(x + w + 1, 47, x + w + 7, 47)
        x += w + 8
    return s.html()


def upload():
    """Layouts and the barriers between them: the tests' round trip, and a texture's path."""
    s = Svg(760, 250, 'l26-upload')
    s.text(20, 20, 'two paths through the layouts: the tests\' round trip, and a texture\'s', 13, INK,
           bold=True)
    bw = 155
    boxes = [(10, ['UNDEFINED', 'just made: no contents'], 'grey'), (205, ['TRANSFER_DST', 'a copy writes it'], 'blue'),
             (400, ['TRANSFER_SRC', 'a copy reads it'], 'blue')]
    for i, (x, lines, col) in enumerate(boxes):
        s.box(x, 50, bw, 52, lines, col, 12, bold_first=True)
        if i + 1 < len(boxes):
            s.arrow(x + bw + 1, 76, boxes[i + 1][0] - 2, 76)
    s.text(570, 72, 'the tests\' round trip:', 11, INK)
    s.text(570, 88, 'in, then out again', 11, INK)
    s.box(400, 128, bw, 52, ['SHADER_READ_ONLY', 'shaders sample it'], 'green', 12, bold_first=True)
    s.path('M 282 103 L 282 154 L 398 154')
    s.text(570, 150, 'a texture\'s path: in, then', 11, INK)
    s.text(570, 166, 'sampled (Lessons 30, 31)', 11, INK)
    s.text(20, 206, 'Each arrow is one change of layout. Step 2 says what records it, and what it must wait for.', 12, INK)
    return s.html()


def halves():
    """A barrier's two halves: what came before, what comes after."""
    s = Svg(760, 230, 'l26-halves')
    s.text(20, 20, 'one barrier, two halves: the stage and access before it, and the stage and access after it', 13, INK, bold=True)
    s.box(20, 50, 210, 70, ['before: the copy in', 'stage TRANSFER', 'access TRANSFER_WRITE'], 'blue', 12, bold_first=True)
    s.box(275, 50, 210, 70, ['the barrier', 'layout TRANSFER_DST', 'to TRANSFER_SRC'], 'amber', 12, bold_first=True)
    s.box(530, 50, 210, 70, ['after: the copy out', 'stage TRANSFER', 'access TRANSFER_READ'], 'green', 12, bold_first=True)
    s.arrow(231, 85, 273, 85)
    s.arrow(486, 85, 528, 85)
    s.text(125, 142, 'source half: srcStageMask,', 11, INK, 'middle')
    s.text(125, 158, 'srcAccessMask', 11, INK, 'middle')
    s.text(635, 142, 'destination half: dstStageMask,', 11, INK, 'middle')
    s.text(635, 158, 'dstAccessMask', 11, INK, 'middle')
    s.text(20, 190, 'The stages say what must finish first, and what must wait. The accesses say which writes are made available,', 12, INK)
    s.text(20, 208, 'and to which reads. A layout change may write the image, so it is ordered as a write, between the two.', 12, INK)
    return s.html()


def granularity():
    """Pages of bufferImageGranularity: a buffer and an optimal image must not share one."""
    s = Svg(760, 210, 'l26-granularity')
    s.text(20, 20, 'one block of memory in pages of bufferImageGranularity bytes: a buffer and an optimal image share none', 13, INK,
           bold=True)
    x0, y, w, pages = 40, 60, 680, 8
    pw = w / pages
    for k in range(pages + 1):
        s.line(x0 + k * pw, y - 8, x0 + k * pw, y + 92, col='#CBD5E0', dashed=True)
    s.text(x0, y - 14, 'page 0', 10, '#718096')
    # top row: wrong, the image starts in the page the buffer ends in
    s.rect(x0, y, 1.6 * pw, 30, 'blue')
    s.rect(x0 + 1.6 * pw, y, 2.2 * pw, 30, 'amber')
    s.text(x0 + 0.8 * pw, y + 19, 'buffer', 11, INK, 'middle')
    s.text(x0 + 2.7 * pw, y + 19, 'image, packed', 11, INK, 'middle')
    # the note sits right of the image, where the page lines run: a patch of the figure's background keeps it clear of them
    s.parts.append(f'<rect x="{x0 + 4.0 * pw - 4:.1f}" y="{y + 5}" width="182" height="20" fill="#F8FAFC"/>')
    s.text(x0 + 4.0 * pw, y + 19, 'page 1 is shared: not allowed', 11, RED)
    # bottom row: the image on whole pages
    y2 = y + 52
    s.rect(x0, y2, 1.6 * pw, 30, 'blue')
    s.rect(x0 + 2 * pw, y2, 3 * pw, 30, 'amber')
    s.rect(x0 + 5 * pw, y2, 1.2 * pw, 30, 'blue')
    s.text(x0 + 0.8 * pw, y2 + 19, 'buffer', 11, INK, 'middle')
    s.text(x0 + 3.5 * pw, y2 + 19, 'image: starts on a page, whole pages', 11, INK, 'middle')
    s.text(x0 + 5.6 * pw, y2 + 19, 'buffer', 11, INK, 'middle')
    s.text(20, 176, 'The bottom row keeps the rule: the image starts on a page and fills whole pages. The course\'s GPU has pages', 12, INK)
    s.text(20, 194, 'of 64 bytes.', 12, INK)
    return s.html()





def membarrier():
    """Step 25: one memory barrier between a fill and the copy that reads it. No image, no layout."""
    s = Svg(760, 236, 'l26-membarrier')
    s.text(20, 20, 'a memory barrier: the same two halves as an image barrier, with no image and no layout', 13, INK, bold=True)
    s.box(20, 50, 210, 70, ['before: the fill', 'stage CLEAR', 'access TRANSFER_WRITE'], 'blue', 12, bold_first=True)
    s.box(275, 50, 210, 70, ['RecordMemoryBarrier', 'srcStage, srcAccess,', 'dstStage, dstAccess'], 'amber', 12, bold_first=True)
    s.box(530, 50, 210, 70, ['after: the copy', 'stage COPY', 'access TRANSFER_READ'], 'green', 12, bold_first=True)
    s.arrow(231, 85, 273, 85)
    s.arrow(486, 85, 528, 85)
    s.text(125, 142, 'the caller names the source half:', 11, INK, 'middle')
    s.text(125, 158, 'what wrote, and where', 11, INK, 'middle')
    s.text(635, 142, 'the caller names the destination', 11, INK, 'middle')
    s.text(635, 158, 'half: what reads, and where', 11, INK, 'middle')
    s.text(20, 194, 'Without it the copy may start while the fill is still writing.', 12, INK)
    return s.html()
