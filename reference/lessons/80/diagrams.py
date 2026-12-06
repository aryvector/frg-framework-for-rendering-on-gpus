"""Lesson 80's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l80-route')
    boxes = [(130, ['Steps 1 to 5', 'timers, measured'], 'purple'), (70, ['Step 6', 'the file'], 'grey'),
             (84, ['Step 7', 'ticks'], 'blue'), (84, ['Step 8', 'the timer'], 'blue'),
             (84, ['Step 9', 'regions'], 'green'), (84, ['Step 10', 'reading'], 'green'),
             (84, ['Step 11', 'the numbers'], 'blue'), (70, ['Step 12', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def regions():
    """Steps 1 and 9: a command buffer with a timer of two regions."""
    s = Svg(760, 200, 'l80-regions')
    s.text(20, 18, 'one command buffer, a timer of 2 regions: 4 queries', 12, INK, bold=True)
    cmds = [('reset 0 to 3', 'grey', 100), ('query 0', 'blue', 70), ('shadow pass', 'amber', 120), ('query 1', 'blue', 70),
            ('query 2', 'green', 70), ('lighting', 'amber', 120), ('query 3', 'green', 70)]
    x = 20
    for name, col, w in cmds:
        s.box(x, 34, w, 34, [name], col, 12)
        x += w + 8
    s.text(20, 96, 'region 0, the shadow pass: query 1 minus query 0, in ticks, times the period', 12, INK)
    s.text(20, 116, 'region 1, the lighting: query 3 minus query 2', 12, INK)
    s.text(20, 146, 'begin at TOP_OF_PIPE, end at BOTTOM_OF_PIPE: the end is written once the work before it is done', 12, INK)
    s.text(20, 166, 'the reset comes first: a query is reset before every write, its first one too (03864)', 12, INK)
    s.text(20, 186, 'the results exist only once the command buffer has run', 12, INK)
    return s.html()


def wrap():
    """Steps 3 and 7: Step 3's region read in 32 bits, its numbers read from renders/make.out (case 5)."""
    out = (Path(__file__).resolve().parent / 'renders' / 'make.out').read_text().splitlines()
    case = out[next(k for k, l in enumerate(out) if l.startswith('5. results read in 32 bits')):]
    b64, e64 = (int(v) for v in next(l for l in case if l.strip().startswith('64 bits:')).split(':')[1].split(','))
    b32, e32 = (int(v) for v in next(l for l in case if l.strip().startswith('32 bits (VK_SUCCESS):')).split(':')[1].split(','))
    assert e32 < b32 and (e32 - b32) % 2**32 == e64 - b64, 'make.out: the 32-bit read did not wrap, or disagrees'
    s = Svg(760, 170, 'l80-wrap')
    s.text(20, 18, 'the low 32 bits, as this GPU gave them: they reach 4294967295, then start again at 0', 12, INK, bold=True)
    s.rect(20, 40, 720, 24, 'grey')
    x0, w = 20, 720
    def X(v): return x0 + w * v / 4294967296.0
    s.rect(X(b32), 40, x0 + w - X(b32), 24, 'amber')
    s.rect(x0, 40, X(e32) - x0, 24, 'amber')
    s.text(X(b32) - 4, 84, f'begin {b32}', 11, INK, 'end')
    s.text(X(e32) + 4, 84, f'end {e32}', 11, INK)
    s.text(20, 112, f'end minus begin, as signed numbers: {e32 - b32}; modulo 2^32: {(e32 - b32) % 2**32} ns', 12, INK)
    s.text(20, 132, f'the 64-bit values of the same region: {e64} - {b64} = {e64 - b64}', 12, INK)
    s.text(20, 158, 'amber: the region; it runs off the top of the counter and on from 0', 12, INK)
    return s.html()


def read_flow():
    """Step 10: GpuTimer::Read."""
    return flow('l80-read', [
        ('start', ['every query of the timer: its value and its availability, 64 bits each']),
        ('do', ['vkGetQueryPoolResults, WITH_AVAILABILITY, no WAIT']),
        ('if', ['an error (VK_NOT_READY is not one)'], ['VulkanCallFailed'], 'red', 'exit'),
        ('do', ['for each region: both queries available?', 'its nanoseconds; otherwise nothing']),
        ('end', ['one optional time a region']),
    ], main_w=470, side_w=200, size=12).html()
