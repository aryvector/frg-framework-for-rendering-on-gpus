"""Lesson 78's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l78-route')
    boxes = [(150, ['Steps 1 to 5', 'out of range, measured'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (100, ['Step 7', 'what it has'], 'blue'), (100, ['Step 8', 'the plan'], 'blue'),
             (100, ['Step 9', 'the bytes'], 'blue'), (100, ['Step 10', 'empty slots'], 'green'), (70, ['Step 11', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def words():
    """Steps 1 and 2: a buffer of 32 words, a descriptor of 4 (renders/make.out 9-33)."""
    s = Svg(760, 260, 'l78-words')
    s.text(20, 18, 'a buffer of 32 words, 1 to 32; its descriptor: offset 0, range 16 bytes, 4 words', 12, INK, bold=True)
    for k in range(32):
        col = 'green' if k < 4 else 'grey'
        s.rect(20 + k * 22, 34, 20, 26, col)
        if k < 8 or k == 20:
            s.text(20 + k * 22 + 10, 52, str(k + 1), 10, INK, 'middle')
    s.text(20, 80, 'green: inside the range, words 0 to 3; grey: in the buffer, past the range', 12, INK)
    rows = [('no robustness', 'reads past the range: the buffer\'s words, 5, 6, 7 ...', 'write to word 20: dropped', 'amber'),
            ('robustBufferAccess', 'reads past the range: 0', 'write to word 20: dropped', 'blue'),
            ('robustBufferAccess2', 'reads past the range: 0', 'write to word 20: dropped', 'blue')]
    for k, (name, read, write, col) in enumerate(rows):
        y = 98 + k * 46
        s.box(20, y, 170, 38, [name], col, 12, bold_first=True)
        s.box(200, y, 340, 38, [read], 'grey', 12)
        s.box(550, y, 190, 38, [write], 'grey', 12)
    s.text(20, 252, 'on the course\'s GPU; without robustness Vulkan promises nothing, and another GPU may differ', 12, INK)
    return s.html()


def plan_flow():
    """Step 8: PlanRobustness."""
    return flow('l78-plan', [
        ('start', ['a request: bufferAccess, bufferAccess2,', 'imageAccess2, nullDescriptor']),
        ('do', ['each feature planned as asked;', 'robustBufferAccess for bufferAccess2 as well']),
        ('do', ['the extension: for robustBufferAccess2,', 'robustImageAccess2 or nullDescriptor']),
        ('if', ['a planned feature the device lacks'], ['refused: every one it lacks, named'], 'red', 'exit'),
        ('end', ['the plan, for ApplyRobustness']),
    ], main_w=430, side_w=230, size=12).html()


def rounding():
    """Steps 5 and 9: a range of 18 bytes on a GPU with an alignment of 4."""
    s = Svg(760, 170, 'l78-rounding')
    s.text(20, 18, 'a range of 18 bytes, robustStorageBufferAccessSizeAlignment 4: the check reaches 20', 12, INK, bold=True)
    for k in range(28):
        col = 'green' if k < 18 else 'amber' if k < 20 else 'grey'
        s.rect(20 + k * 26, 36, 24, 28, col)
        if k % 4 == 0:
            s.text(20 + k * 26 + 12, 82, str(k), 10, INK, 'middle')
    s.text(20, 108, 'green: the range; amber: bytes 18 and 19, past the range: may still be read from the buffer (not seen here)', 12, INK)
    s.text(20, 128, 'grey: past the rounded range: read as 0, written to nowhere', 12, INK)
    s.text(20, 156, 'the course\'s GPU has an alignment of 1: there, the check reaches the range exactly', 12, INK)
    return s.html()


def null_table():
    """Steps 4 and 10: what may be VK_NULL_HANDLE (renders/make.out, cases 13 and 14)."""
    s = Svg(760, 244, 'l78-null')
    s.text(20, 18, 'a descriptor written with VK_NULL_HANDLE, as validation layer 1.4.357 judged it', 12, INK, bold=True)
    s.box(20, 30, 250, 30, ['the descriptor'], 'grey', 12, bold_first=True)
    s.box(280, 30, 220, 30, ['nullDescriptor on'], 'grey', 12, bold_first=True)
    s.box(510, 30, 230, 30, ['off'], 'grey', 12, bold_first=True)
    rows = [('a buffer, offset 0, VK_WHOLE_SIZE', ('allowed', 'green'), ('02998, buffer-parameter', 'red')),
            ('a buffer, another offset or range', ('02999', 'red'), ('02998, buffer-parameter', 'red')),
            ('a sampled, storage or combined image', ('allowed', 'green'), ('02997', 'red')),
            ('a uniform or storage texel buffer', ('allowed', 'green'), ('02995', 'red')),
            ('an input attachment', ('07683', 'red'), ('07683', 'red'))]
    for k, (name, on, off) in enumerate(rows):
        y = 66 + k * 30
        s.box(20, y, 250, 26, [name], 'grey', 11)
        s.box(280, y, 220, 26, [on[0]], on[1], 11)
        s.box(510, y, 230, 26, [off[0]], off[1], 11)
    s.text(20, 236, 'red: the VUIDs the layer reported; off, another offset or range drew no 02999', 12, INK)
    return s.html()
