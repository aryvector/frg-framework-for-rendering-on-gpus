"""Lesson 66's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l66-route')
    boxes = [(140, ['Steps 1 to 5', 'barriers, measured'], 'purple'), (72, ['Step 6', 'the file'], 'grey'),
             (92, ['Step 7', 'the table'], 'green'), (92, ['Step 8', 'any at all?'], 'green'),
             (92, ['Step 9', 'the barrier'], 'green'), (92, ['Step 10', 'too wide?'], 'green'), (70, ['Step 11', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def table():
    """Steps 1 and 7: the usage table, as this lesson writes it."""
    rows = [('ColourAttachment', 'COLOR_ATTACHMENT_OUTPUT', 'COLOR_ATTACHMENT read, write', 'COLOR_ATTACHMENT_OPTIMAL'),
            ('DepthAttachment', 'EARLY and LATE tests', 'DEPTH_STENCIL read, write', 'DEPTH_STENCIL_ATTACHMENT_OPTIMAL'),
            ('SampledTexture', 'FRAGMENT_SHADER', 'SHADER_SAMPLED_READ', 'SHADER_READ_ONLY_OPTIMAL'),
            ('StorageRead', 'COMPUTE_SHADER', 'SHADER_STORAGE_READ', 'GENERAL'),
            ('StorageWrite', 'COMPUTE_SHADER', 'SHADER_STORAGE_WRITE', 'GENERAL'),
            ('TransferSource', 'COPY', 'TRANSFER_READ', 'TRANSFER_SRC_OPTIMAL'),
            ('TransferDest', 'COPY', 'TRANSFER_WRITE', 'TRANSFER_DST_OPTIMAL'),
            ('Present', 'COLOR_ATTACHMENT_OUTPUT', 'none', 'PRESENT_SRC_KHR')]
    s = Svg(760, 52 + len(rows) * 32, 'l66-table')
    xs, ws = [10, 130, 320, 518], [116, 184, 192, 236]
    for x, w, h in zip(xs, ws, ['the usage', 'stage', 'access', 'layout']):
        s.text(x + 4, 22, h, 12, INK, bold=True)
    for r, row in enumerate(rows):
        y = 32 + r * 32
        for c, (x, w, t) in enumerate(zip(xs, ws, row)):
            writes = 'write' in row[2] or 'WRITE' in row[2]
            col = 'blue' if c == 0 else ('amber' if c == 2 and writes else 'grey')
            s.box(x, y, w, 26, [t], col, 10, bold_first=(c == 0))
    s.text(10, 44 + len(rows) * 32, 'Amber: a usage that writes. Step 2 measures the first two rows, Step 4 the last.', 12, INK)
    return s.html()


def halves():
    """Step 1: an edge between two uses of one image becomes one barrier, each half from one usage."""
    s = Svg(760, 190, 'l66-halves')
    s.box(20, 30, 200, 56, ['the earlier pass', 'ColourAttachment'], 'blue', 12, bold_first=True)
    s.box(540, 30, 200, 56, ['the later pass', 'SampledTexture'], 'blue', 12, bold_first=True)
    s.box(250, 22, 260, 72, ['the barrier', 'source: what must finish', 'destination: what must wait'], 'amber', 12, bold_first=True)
    s.arrow(222, 58, 248, 58)
    s.arrow(512, 58, 538, 58)
    s.text(20, 122, 'source half: COLOR_ATTACHMENT_OUTPUT, and of its accesses the write only; old layout COLOR_ATTACHMENT_OPTIMAL', 11, INK)
    s.text(20, 144, 'destination half: FRAGMENT_SHADER, SHADER_SAMPLED_READ; new layout SHADER_READ_ONLY_OPTIMAL', 11, INK)
    s.text(20, 172, 'Each half comes from one row of the table: the pass author names a usage, and nothing else.', 12, INK, bold=True)
    return s.html()


def needs():
    """Steps 3 and 8: NeedsBarrier."""
    return flow('l66-needs', [
        ('start', ['two uses of one image, before and after']),
        ('if', ['a write on either side', 'kWriteAccesses in either access'], ['a barrier: a write must be ordered', 'against the use before or after it'], 'amber', 'exit'),
        ('if', ['the layouts differ', 'two reads, each in its own layout'], ['a barrier: the change of layout', 'is a write, after the read'], 'amber', 'exit'),
        ('end', ['no barrier: two reads, one layout']),
    ], main_w=330, side_w=300, size=12).html()


def failures():
    """Step 5: the three ways a barrier is wrong, and the one BarrierIsOverbroad finds."""
    s = Svg(760, 200, 'l66-failures')
    rows = [('missing', 'no barrier where one is needed', 'a race: right on one run, wrong on another', 'red'),
            ('too narrow', 'a barrier missing a stage or an access', 'the same race, with a barrier in sight', 'red'),
            ('too wide', 'covers what is needed, and more', 'right, and slower: work that could overlap waits', 'amber')]
    for k, (name, what, cost, col) in enumerate(rows):
        y = 20 + k * 52
        s.box(20, y, 120, 40, [name], col, 12, bold_first=True)
        s.text(156, y + 17, what, 12, INK)
        s.text(156, y + 34, cost, 12, SOFT)
    s.text(20, 186, 'BarrierIsOverbroad answers for the third: it covers what is required, and differs from it.', 12, INK, bold=True)
    return s.html()


def overbroad():
    """Step 10: BarrierIsOverbroad, the two questions in words (the layouts are in neither)."""
    return flow('l66-overbroad', [
        ('start', ['a proposed barrier, and the one the table requires', 'four masks each: stages and accesses, both halves']),
        ('if', ['does any of the four masks miss a required bit?', 'a bit that stands for others counts as them (Step 5)'],
         ['not overbroad: too narrow,', 'a missing dependency (wrong)'], 'red', 'exit'),
        ('if', ['are all four masks the same as required?', 'bit for bit'], ['not overbroad: its masks', 'are the required ones'], 'green', 'exit'),
        ('end', ['overbroad: it covers what is required, and more'], 'amber'),
    ], main_w=420, side_w=260, size=12).html()
