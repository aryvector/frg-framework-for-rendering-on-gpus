"""Lesson 41's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, GREEN = '#2D3748', '#718096', '#C53030', '#2F855A'


def route():
    s = Svg(760, 92, 'l41-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 6', 'slots, reused and measured'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 223, 47)
    s.box(224, 22, 100, 50, ['Step 7', 'one file'], 'grey', 11, bold_first=True)
    s.arrow(325, 47, 337, 47)
    s.box(338, 22, 120, 50, ['Steps 8, 9', 'counts, Acquire'], 'blue', 11, bold_first=True)
    s.arrow(459, 47, 471, 47)
    s.box(472, 22, 120, 50, ['Step 10', 'Release'], 'blue', 11, bold_first=True)
    s.arrow(593, 47, 605, 47)
    s.box(606, 22, 144, 50, ['Steps 11, 12', 'EndFrame, the tests'], 'green', 11, bold_first=True)
    return s.html()


def table():
    """Step 1: one table, and draws that carry an index into it."""
    s = Svg(760, 250, 'l41-table')
    s.text(20, 22, 'bindless: every texture in one table, and each draw carries the number of its slot', 13, INK, bold=True)
    s.text(20, 52, 'the table, one descriptor per slot (Lesson 42 builds it)', 12, SOFT)
    names = ['brick', 'grass', 'free', 'rock', 'sky', 'free']
    for i, n in enumerate(names):
        col = 'grey' if n == 'free' else 'blue'
        s.box(20 + i * 86, 62, 80, 44, [f'slot {i}', n], col, 11, bold_first=True)
    s.box(20, 150, 200, 44, ['draw: the wall', 'push constant: slot 0'], 'green', 11, bold_first=True)
    s.box(250, 150, 200, 44, ['draw: the field', 'push constant: slot 1'], 'green', 11, bold_first=True)
    s.box(480, 150, 200, 44, ['draw: the cliff', 'push constant: slot 3'], 'green', 11, bold_first=True)
    s.arrow(120, 149, 60, 108)
    s.arrow(350, 149, 146, 108)
    s.arrow(580, 149, 318, 108)
    s.text(20, 226, 'A number in a draw is only a number: it means whatever that slot holds when the GPU runs the draw.', 12, INK)
    return s.html()


def states():
    """Step 2: free, in use, pending."""
    s = Svg(760, 246, 'l41-states')
    s.text(20, 22, 'every slot is in exactly one of three states', 13, INK, bold=True)
    s.box(20, 70, 170, 56, ['free', 'nobody holds it'], 'grey', 12, bold_first=True)
    s.box(295, 70, 170, 56, ['in use', 'a texture holds it'], 'blue', 12, bold_first=True)
    s.box(570, 70, 170, 56, ['pending', 'released; a frame in', 'flight may still read it'], 'amber', 12, bold_first=True)
    s.arrow(191, 88, 293, 88)
    s.text(242, 80, 'Acquire', 12, INK, 'middle')
    s.arrow(466, 88, 568, 88)
    s.text(517, 80, 'Release', 12, INK, 'middle')
    s.path('M 655 127 C 655 175, 105 175, 105 128')
    s.text(380, 190, 'EndFrame, once the deferral (framesInFlight) has passed since the release', 12, INK, 'middle')
    s.text(20, 214, 'With frames in flight, skipping pending, or leaving it too soon, is the bug of Step 3;', 12, INK)
    s.text(20, 232, 'with a deferral of 0, Release frees at once (Step 10).', 12, INK)
    return s.html()


def timeline():
    """Step 3: two frames in flight; frame k's texture, released in frame k, reused by frame k + 1 or k + 2."""
    s = Svg(760, 300, 'l41-timeline')
    s.text(20, 22, 'two frames in flight: the GPU still runs frame k\'s draw while the CPU records frame k + 1', 13, INK, bold=True)
    for y0, title, ok in ((44, 'deferred by 1: frame 1 gets slot 0 back and writes texture 1 into it', False),
                          (166, 'deferred by 2: frame 1 gets a new slot; slot 0 comes back for frame 2, after frame 0\'s fence', True)):
        s.text(20, y0 + 12, title, 12, INK, bold=True)
        s.text(20, y0 + 44, 'CPU', 11, SOFT)
        s.text(20, y0 + 84, 'GPU', 11, SOFT)
        s.box(60, y0 + 26, 170, 28, ['frame 0: slot 0 = texture 0'], 'blue', 11)
        s.box(240, y0 + 26, 210, 28, [('frame 1: slot 0 = texture 1' if not ok else 'frame 1: slot 1 = texture 1')],
              'red' if not ok else 'blue', 11)
        s.box(160, y0 + 66, 300, 28, ['frame 0\'s work, then its draw reads slot 0'], 'green', 11)
        if not ok:
            s.arrow(345, y0 + 55, 440, y0 + 66)
            s.text(470, y0 + 84, 'reads texture 1: the wrong one', 11, RED)
        else:
            s.text(470, y0 + 84, 'reads texture 0', 11, GREEN)
    s.text(20, 290, 'Released in frame 0, slot 0 is safe only once frame 0 has finished: frame 2, which waits for frame 0\'s fence.', 12, INK)
    return s.html()


def acquire_flow():
    """Step 9: Acquire. Two real checks; both "yes" ways end in the same box, the slot handed out."""
    s = Svg(760, 342, 'l41-acquire-flow')
    L, W, R, RW, H = 20, 400, 470, 270, 48
    s.box(L, 14, W, H, ['Acquire()', 'a texture wants a slot'], 'grey', 12, bold_first=True)
    s.arrow(L + W / 2, 14 + H, L + W / 2, 94)
    s.box(L, 96, W, H, ['a slot on the free list?', 'given back, and safe again'], 'amber', 12, bold_first=True)
    s.box(R, 96, RW, H, ['take the last one,', 'and take it off the list'], 'blue', 12)
    s.arrow(L + W, 120, R - 2, 120); s.text(L + W + 25, 114, 'yes', 12, INK, 'middle')
    s.arrow(L + W / 2, 96 + H, L + W / 2, 176); s.text(L + W / 2 + 8, 165, 'no', 12, INK)
    s.box(L, 178, W, H, ['a slot never handed out left?', 'one below the capacity'], 'amber', 12, bold_first=True)
    s.box(R, 178, RW, H, ['take it, and move the next', 'unused one on by 1'], 'blue', 12)
    s.arrow(L + W, 202, R - 2, 202); s.text(L + W + 25, 196, 'yes', 12, INK, 'middle')
    s.arrow(L + W / 2, 178 + H, L + W / 2, 258); s.text(L + W / 2 + 8, 247, 'no', 12, INK)
    s.box(L, 260, W, H, ['neither: the table is full', 'answer nothing (std::nullopt)'], 'red', 12)
    s.box(R, 260, RW, H, ['the slot is out: mark it held,', 'count it in use, return it'], 'green', 12)
    s.arrow(R + RW / 2, 178 + H, R + RW / 2, 258)
    s.path(f'M{R + RW},120 L752,120 L752,284 L{R + RW + 2},284')
    s.text(380, 334, 'A slot given back comes first, so the table stays as small as it can.', 12, INK, 'middle')
    return s


def release_flow():
    """Step 10: Release."""
    return flow('l41-release-flow', [
        ('start', ['Release(index)', 'a texture gives its slot back']),
        ('if', ['outside the table, or not held?', 'the range is asked first'], ['return false', 'nothing changes'], 'red', 'exit'),
        ('do', ['no longer held, and one fewer in use']),
        ('do', ['safe at once, by EndFrame\'s own rule? (only with 0 frames in flight)',
                'yes: onto the free list; no: pending, with the frame it was released in']),
        ('end', ['return true']),
    ], main_w=490, side_w=160, size=12)


def endframe_flow():
    """Step 11: EndFrame."""
    return flow('l41-endframe-flow', [
        ('start', ['EndFrame()', 'once a frame, after its last Release']),
        ('do', ['count one more frame first', 'the next frame starts']),
        ('do', ['for each pending slot:', 'old enough (released frame + frames in flight reached)?',
                'then onto the free list; otherwise into a new list of those still waiting']),
        ('end', ['the new list becomes the pending list', 'only the waiting ones stay pending; nothing erased mid-walk']),
    ], main_w=560, side_w=150, size=12)
