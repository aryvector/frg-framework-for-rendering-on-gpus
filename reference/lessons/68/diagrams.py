"""Lesson 68's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l68-route')
    boxes = [(150, ['Steps 1 to 6', 'barriers, measured'], 'purple'), (80, ['Step 7', 'the files'], 'grey'),
             (190, ['Steps 8 to 12', 'App A, the glow'], 'blue'), (190, ['Steps 13 to 16', 'App B, the painter'], 'green'),
             (80, ['Step 17', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def promises():
    """Step 1: one barrier, two dependencies, four masks."""
    s = Svg(760, 250, 'l68-promises')
    s.box(20, 30, 200, 60, ['before the barrier', 'dispatch 0 writes A'], 'blue', 12, bold_first=True)
    s.box(540, 30, 200, 60, ['after the barrier', 'dispatch 1 reads A'], 'blue', 12, bold_first=True)
    s.box(250, 20, 260, 34, ['execution: the stages'], 'amber', 12, bold_first=True)
    s.box(250, 66, 260, 34, ['memory: the accesses'], 'green', 12, bold_first=True)
    s.arrow(222, 60, 248, 37)
    s.arrow(222, 60, 248, 83)
    s.arrow(512, 37, 538, 60)
    s.arrow(512, 83, 538, 60)
    s.text(20, 130, 'source stage: the work before that must finish. Destination stage: the work after that waits.', 12, INK)
    s.text(20, 152, 'source access: the writes made available. Destination access: the reads and writes they are made visible to.', 12, INK)
    s.text(20, 184, 'Stages alone order the work, and leave what it wrote unseen to the work after (Step 3).', 12, INK, bold=True)
    s.text(20, 206, 'Here: COMPUTE_SHADER to COMPUTE_SHADER, SHADER_STORAGE_WRITE to SHADER_STORAGE_READ.', 12, INK)
    s.text(20, 228, 'Lesson 66\'s BarrierFor(StorageWrite, StorageRead) gives exactly that.', 12, SOFT)
    return s.html()


def stages():
    """Step 2: the stages a barrier names, in the order a draw goes through them, and the others."""
    s = Svg(760, 270, 'l68-stages')
    s.text(20, 20, 'a draw, its main stages in order', 12, INK, bold=True)
    draw = ['DRAW_INDIRECT', 'VERTEX_ATTRIBUTE_INPUT', 'VERTEX_SHADER', 'EARLY_FRAGMENT_TESTS', 'FRAGMENT_SHADER',
            'LATE_FRAGMENT_TESTS', 'COLOR_ATTACHMENT_OUTPUT']
    y = 34
    for k, name in enumerate(draw):
        x = 10 + (k % 4) * 188
        yy = y + (k // 4) * 54
        s.box(x, yy, 182, 34, [name], 'blue', 10)
        if k % 4 != 3 and k + 1 < len(draw):
            s.arrow(x + 183, yy + 17, x + 187, yy + 17)
    s.path('M664,68 L664,80 L100,80 L100,86', arrow=True)
    s.text(20, 168, 'a dispatch, a copy, a blit, a clear', 12, INK, bold=True)
    for k, name in enumerate(['COMPUTE_SHADER', 'COPY', 'BLIT', 'CLEAR']):
        s.box(10 + k * 188, 180, 182, 34, [name], 'green', 10)
    s.text(20, 240, 'Each access is done at the stages that can do it: a storage image read by a compute shader, at COMPUTE_SHADER.', 12, INK)
    s.text(20, 260, 'ALL_COMMANDS stands for every stage; NONE for none.', 12, INK)
    return s.html()


def frame_a():
    """Steps 10 to 12: App A's frame in the order it is recorded, each barrier with its two sides."""
    return flow('l68-frame-a', [
        ('start', ['ExecuteIteration: one command buffer', 'begun, recorded, ended, submitted once']),
        ('do', ['barrier, level 0: nothing, UNDEFINED', 'to COMPUTE_SHADER, SHADER_STORAGE_WRITE, GENERAL'], 'amber'),
        ('do', ['the dispatch: the sign into level 0,', '32 x 32 groups of 8 x 8']),
        ('do', ['barrier, level 0: COMPUTE_SHADER, SHADER_STORAGE_WRITE', 'to BLIT, TRANSFER_READ, TRANSFER_SRC_OPTIMAL;',
                'levels 1 to 8: nothing, UNDEFINED', 'to BLIT, TRANSFER_WRITE, TRANSFER_DST_OPTIMAL'], 'amber'),
        ('do', ['for each level k from 1 to 8: the blit of level k - 1', 'into level k, then, but after the last,',
                'barrier, level k alone: BLIT, TRANSFER_WRITE', 'to BLIT, TRANSFER_READ, TRANSFER_SRC_OPTIMAL'], 'amber'),
        ('do', ['barrier, levels 0 to 7: BLIT, no access;', 'level 8: BLIT, TRANSFER_WRITE; both to FRAGMENT_SHADER,',
                'SHADER_SAMPLED_READ, SHADER_READ_ONLY_OPTIMAL'], 'amber'),
        ('end', ['the target to COLOR_ATTACHMENT_OPTIMAL; the rendering:', 'one triangle, the fragment shader sampling',
                 'the chain; the target to FinalLayout(); Submit']),
    ], main_w=520, side_w=0, size=12, total_w=600).html()


def chain():
    """Step 12: the levels, each blitted from the one before, and the barrier on the level just written."""
    s = Svg(760, 250, 'l68-chain')
    sizes = [(0, 256, 96), (1, 128, 72), (2, 64, 54), (3, 32, 40)]
    x = 20
    pos = []
    for level, n, side in sizes:
        y = 70 + (96 - side) / 2
        s.box(x, y, side, side, [f'{level}', f'{n}'], 'blue' if level else 'green', 11, bold_first=True)
        pos.append((x, y, side))
        x += side + 110
    s.text(pos[0][0] + 48, 58, 'written by the dispatch', 11, INK, 'middle')
    for k in range(1, len(pos)):
        (x0, y0, w0), (x1, y1, w1) = pos[k - 1], pos[k]
        s.arrow(x0 + w0 + 4, 118, x1 - 4, 118)
        s.text((x0 + w0 + x1) / 2, 110, f'blit {k}', 11, INK, 'middle', bold=True)
    s.text(x - 80, 118, '... to level 8,', 11, INK)
    s.text(x - 80, 134, '1 x 1', 11, INK)
    s.text(20, 196, 'Before blit k + 1 reads level k, a barrier on that level alone: BLIT, TRANSFER_WRITE to BLIT,', 12, INK)
    s.text(20, 214, 'TRANSFER_READ, and TRANSFER_DST_OPTIMAL to TRANSFER_SRC_OPTIMAL. Level 0 was written by the', 12, INK)
    s.text(20, 232, 'dispatch, so its barrier starts from COMPUTE_SHADER, SHADER_STORAGE_WRITE.', 12, INK)
    return s.html()


def buffer():
    """Steps 14 to 16: App B's one buffer, its two parts, the three commands that use them, and the two barriers."""
    s = Svg(760, 300, 'l68-buffer')
    s.text(20, 22, 'the paint buffer, one VkBuffer: TRANSFER_DST, STORAGE_BUFFER, VERTEX_BUFFER', 12, INK, bold=True)
    s.box(20, 120, 190, 50, ['bytes 0 to 239', 'the five strokes'], 'amber', 11, bold_first=True)
    s.rect(210, 120, 40, 50, 'grey')
    s.box(250, 120, 490, 50, ['bytes 1024 to 82943', 'the vertices: 5 strokes x 256 sections x 2 x 32 bytes'], 'green', 11,
          bold_first=True)
    s.box(20, 40, 190, 50, ['1. the copy', 'COPY, TRANSFER_WRITE'], 'grey', 11, bold_first=True)
    s.arrow(115, 92, 115, 118)
    s.box(230, 40, 270, 50, ['2. the dispatch', 'COMPUTE_SHADER, storage'], 'blue', 11, bold_first=True)
    s.path('M245,92 L245,104 L180,104 L180,118', arrow=True)
    s.arrow(430, 92, 430, 118)
    s.text(438, 110, 'writes', 10, INK)
    s.text(150, 112, 'reads', 10, INK)
    s.box(520, 40, 220, 50, ['3. the draw', 'VERTEX_ATTRIBUTE_INPUT'], 'purple', 11, bold_first=True)
    s.arrow(630, 118, 630, 92)
    s.text(638, 110, 'reads', 10, INK)
    s.text(20, 200, 'barrier 1, bytes 0 to 239: COPY, TRANSFER_WRITE', 12, INK)
    s.text(40, 218, 'to COMPUTE_SHADER, SHADER_STORAGE_READ', 12, INK)
    s.text(360, 200, 'barrier 2, bytes 1024 on: COMPUTE_SHADER,', 12, INK)
    s.text(380, 218, 'SHADER_STORAGE_WRITE to', 12, INK)
    s.text(380, 236, 'VERTEX_ATTRIBUTE_INPUT, VERTEX_ATTRIBUTE_READ', 12, INK)
    s.text(20, 266, 'A barrier on a buffer names its bytes: the work before wrote them, the work after reads them.', 12, SOFT)
    s.text(20, 286, 'The vertex shader does not read the buffer: the vertex input reads it, before any shader runs.', 12, SOFT)
    return s.html()


def strip():
    """Step 15: one ribbon's vertices, two a section, and the triangles a strip makes of them."""
    s = Svg(760, 240, 'l68-strip')
    xs = [80 + 140 * k for k in range(4)]
    top, bottom = 60, 150
    pts = []
    for k, x in enumerate(xs):
        pts.append((x, top + (8 if k in (0, 3) else 0)))
        pts.append((x, bottom - (8 if k in (0, 3) else 0)))
    for k in range(len(pts) - 2):
        a, b, c = pts[k], pts[k + 1], pts[k + 2]
        s.path(f'M{a[0]},{a[1]} L{b[0]},{b[1]} L{c[0]},{c[1]} Z', arrow=False)
    for k, (x, y) in enumerate(pts):
        s.rect(x - 11, y - 11, 22, 22, 'green' if k % 2 == 0 else 'amber', 11)
        s.text(x, y + 4, str(k), 11, INK, 'middle', bold=True)
    s.arrow(40, 105, 600, 105, dashed=True)
    s.text(610, 101, 'the stroke, from its', 11, INK)
    s.text(610, 117, 'from to its to', 11, INK)
    s.text(20, 196, 'Section i gives vertex 2i (green, on the left as one walks along the stroke) and 2i + 1 (amber, on the right).', 12, INK)
    s.text(20, 218, 'A strip makes a triangle of each vertex and the two before it: 0 1 2, then 1 3 2 (Vulkan swaps the last two of', 12, INK)
    s.text(20, 238, 'every odd triangle, Lesson 22, Step 3), so all wind one way: 2 x sections vertices, 2 x sections - 2 triangles.', 12, INK)
    return s.html()
