"""Lesson 60's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l60-route')
    boxes = [(170, ['Steps 1 to 6', 'pools, threads, measured'], 'purple'), (84, ['Step 7', 'the file'], 'grey'),
             (120, ['Step 8', 'the plan, checked'], 'green'), (120, ['Step 9', 'the pools'], 'blue'), (120, ['Step 10', 'a frame reset'], 'blue'),
             (76, ['Step 11', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def grid():
    """Step 2: 3 threads at 2 frames in flight, 6 pools, and IndexFor's layout."""
    s = Svg(760, 250, 'l60-grid')
    s.text(20, 22, 'CommandPoolSet{3, 2}: Count() = 3 x 2 = 6 pools; IndexFor(thread, frame) = (frame % 2) x 3 + thread % 3', 12, INK, bold=True)
    for t in range(3):
        s.text(170 + t * 170 + 70, 52, f'thread {t}', 12, INK, 'middle', bold=True)
    for f in range(2):
        s.text(20, 92 + f * 70, f'frame slot {f}', 12, INK, bold=True)
        for t in range(3):
            i = f * 3 + t
            s.box(170 + t * 170, 66 + f * 70, 140, 48, [f'pool {i}', f'IndexFor({t}, {f})'], 'blue' if f == 0 else 'green', 11, bold_first=True)
    s.text(20, 222, 'Frames 0, 2, 4 ... use slot 0\'s row; 1, 3, 5 ... slot 1\'s. A thread always records from its own column,', 12, INK)
    s.text(20, 242, 'and a row is reset whole (ResetFramePools) once its frame\'s fence has signalled.', 12, INK)
    return s.html()


def frames():
    """Step 2: why a thread needs a pool for each frame slot: frame 0 still runs while frame 1 records."""
    s = Svg(760, 190, 'l60-frames')
    s.text(20, 22, 'thread 0 of 3, two frames in flight (pool numbers as in the grid below: CommandPoolSet{3, 2})', 12, INK, bold=True)
    s.box(20, 40, 200, 40, ['frame 0: record, pool 0'], 'blue', 11)
    s.box(230, 40, 300, 40, ['frame 0: the GPU runs it (pending)'], 'amber', 11)
    s.box(230, 96, 200, 40, ['frame 1: record, pool 3'], 'green', 11)
    s.box(540, 40, 200, 40, ['fence 0 signals: reset pool 0'], 'grey', 11)
    s.text(20, 164, 'Frame 1 records while frame 0 is pending. One pool for both could not be reset for frame 1 without', 12, INK)
    s.text(20, 182, 'resetting a pool with a pending buffer, which Vulkan forbids (VUID 00040, Step 3).', 12, INK)
    return s.html()


def plan_flow():
    """Step 8: what ValidateRecordingPlan decides for one pair of the plan, in the order the code asks."""
    return flow('l60-plan-flow', [
        ('start', ['one pair of the plan', 'every pair is looked at exactly once']),
        ('if', ['two different pools?', 'they cannot race'], ['nothing: the next pair'], 'grey', 'exit'),
        ('if', ['one pool: two different threads?', 'they may record at once'], ['"pool P is recorded from two threads"', 'the first rule (Step 1)'], 'red', 'exit'),
        ('if', ['one thread: two different frame slots?', 'both slots are in flight together'], ['"pool P is reused across frames"', 'the second rule (Step 2)'], 'red', 'exit'),
        ('end', ['one pool, one thread, one slot: nothing', 'the two recordings follow one another on that thread']),
    ], main_w=380, side_w=300, size=12).html()


def plan_pairs():
    """Step 8: the plan of the test "Every conflicting pair is reported", its ten pairs, and why it gives two messages."""
    s = Svg(760, 300, 'l60-plan-pairs')
    s.text(20, 22, 'Five entries {thread, frame slot, pool}: ten pairs, three of them on one pool', 12, INK, bold=True)
    entries = [(0, 0, 1), (0, 0, 1), (2, 0, 1), (0, 1, 4), (1, 1, 5)]
    for k, (th, sl, po) in enumerate(entries):
        s.box(20, 40 + k * 46, 250, 36, [f'entry {k}: thread {th}, slot {sl}, pool {po}'], 'blue' if po == 1 else 'grey', 11)
    pairs = [('0 and 1: pool 1, one thread, one slot', 'nothing', 'green'),
             ('0 and 2: pool 1, threads 0 and 2', 'recorded from two threads', 'red'),
             ('1 and 2: pool 1, threads 0 and 2', 'recorded from two threads', 'red')]
    for k, (l1, l2, col) in enumerate(pairs):
        s.box(330, 40 + k * 62, 410, 50, [l1, l2], col, 11, bold_first=True)
    s.text(330, 236, 'The other seven pairs name two different pools: skipped.', 12, INK)
    s.text(20, 280, 'Two messages: the two pairs of pool 1 whose threads differ. A check that stopped at the first would give one.', 12, INK)
    return s.html()
