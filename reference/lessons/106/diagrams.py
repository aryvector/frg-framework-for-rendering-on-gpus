"""Lesson 106's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()


def moves(i, f):
    """Whether object i moves on frame f (Lesson 106, Step 2; on frame 0 every object is marked anyway)."""
    return (i + f) % 3 == 0


def run(clear_every, max_gap):
    """The tracker over the six frames: for each frame, the stale objects of its slot before the upload, and the ranges."""
    stale = [0b11] * 16
    frames = []
    for f in range(6):
        slot = f % 2
        for i in range(16):
            if moves(i, f):
                stale[i] = 0b11
        before = [i for i in range(16) if (stale[i] >> slot) & 1]
        ranges, last = [], None
        for i in before:
            if last is not None and i - last - 1 <= max_gap:
                ranges[-1][1] = i + 1
            else:
                ranges.append([i, i + 1])
            last = i
            stale[i] = 0 if clear_every else stale[i] & ~(1 << slot)
        frames.append((slot, before, ranges))
    return frames


def route():
    s = Svg(760, 92, 'l106-route')
    boxes = [(170, ['Steps 1 to 5', 'uploads, measured'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (110, ['Step 7', 'the bits'], 'blue'), (110, ['Step 8', 'the uploads'], 'blue'), (120, ['Step 9', 'their checks'], 'green'),
             (90, ['Step 10', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def slots():
    """Steps 1 and 3: one object's two stale bits over six frames, cleared by its own slot, and cleared by both at once."""
    s = Svg(760, 300, 'l106-slots')
    s.text(20, 18, 'object 2, which moves on frames 1 and 4: each slot\'s bit, set by a move, cleared when that slot uploads', 12, INK, bold=True)
    x0, w = 200, 90
    for f in range(6):
        s.text(x0 + f * w + w / 2, 44, f'frame {f}, slot {f % 2}', 10, INK, 'middle', bold=True)
        if moves(2, f):
            s.text(x0 + f * w + w / 2, 58, 'moves', 10, '#C05621', 'middle')
    for row, (clear_every, title) in enumerate([(False, 'each slot clears its own bit'), (True, 'every slot cleared at once')]):
        y0 = 80 + row * 100
        s.text(20, y0 + 14, title, 11, INK, bold=True)
        bits = 0b11                                              # stale in both at the start
        copies = [None, None]                                    # the frame whose position each copy holds
        for f in range(6):
            slot = f % 2
            if moves(2, f):
                bits = 0b11
            uploads = (bits >> slot) & 1
            if uploads:
                copies[slot] = f
                bits = 0 if clear_every else bits & ~(1 << slot)
            last_move = max(g for g in range(f + 1) if g == 0 or moves(2, g))
            right = copies[slot] is not None and copies[slot] >= last_move
            col = 'green' if right else 'red'
            s.box(x0 + f * w + 4, y0, w - 8, 26, ['uploads' if uploads else 'nothing'], 'blue' if uploads else 'grey', 10)
            s.box(x0 + f * w + 4, y0 + 32, w - 8, 26, ['drawn right' if right else 'drawn wrong'], col, 10)
        s.text(20, y0 + 30, 'the slot\'s upload,', 10, SOFT)
        s.text(20, y0 + 44, 'then its frame', 10, SOFT)
    wrong = []
    bits, copies = 0b11, [None, None]
    for f in range(6):
        slot = f % 2
        if moves(2, f):
            bits = 0b11
        if (bits >> slot) & 1:
            copies[slot] = f
            bits = 0
        if copies[slot] is None or copies[slot] < max(g for g in range(f + 1) if g == 0 or moves(2, g)):
            wrong.append(f)
    assert wrong == [2, 5], wrong
    s.text(20, 284, 'Cleared at once, a move one slot uploads never reaches the other copy: frames 2 and 5 draw object 2 where it was.', 11, INK)
    return s.html()


def ranges():
    """Step 2: frame 2's stale objects in slot 0, and the copy ranges, merged across one clean object and across none."""
    s = Svg(760, 230, 'l106-ranges')
    s.text(20, 18, 'frame 2, slot 0: the objects its copy is missing, and the ranges that copy them', 12, INK, bold=True)
    merged = run(False, 1)[2]
    apart = run(False, 0)[2]
    assert '224 bytes in 1 range' in OUT[5] and '160 bytes in 5 ranges' in OUT[14], (OUT[5], OUT[14])
    assert sum(b - a for a, b in merged[2]) * 16 == 224 and len(merged[2]) == 1
    assert sum(b - a for a, b in apart[2]) * 16 == 160 and len(apart[2]) == 5
    w, x0 = 40, 60
    for i in range(16):
        st = i in merged[1]
        s.box(x0 + i * w, 40, w - 4, 30, [str(i)], 'amber' if st else 'grey', 10)
    s.text(x0, 90, 'amber: missing from slot 0\'s copy, moved on frame 1 or frame 2', 10, SOFT)
    for row, (rs, title) in enumerate([(merged[2], 'merged across one clean object: 1 range, 224 bytes'),
                                       (apart[2], 'merged across none: 5 ranges, 160 bytes')]):
        y = 120 + row * 50
        s.text(x0, y - 6, title, 11, INK, bold=True)
        for a, b in rs:
            s.rect(x0 + a * w, y, (b - a) * w - 4, 14, 'blue', rx=3)
    s.text(20, 222, 'Each range is one region of the copy command: fewer regions for more bytes, or the reverse.', 11, INK)
    return s.html()
