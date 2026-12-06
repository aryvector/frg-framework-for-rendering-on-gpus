"""Lesson 108's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l108-route')
    boxes = [(160, ['Steps 1 to 5', 'what helps, measured'], 'purple'), (70, ['Step 6', 'the file'], 'grey'),
             (120, ['Step 7', 'names and labels'], 'blue'), (120, ['Step 8', 'a queue\'s labels'], 'blue'),
             (110, ['Step 9', 'a fault'], 'green'), (70, ['Step 10', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def _buffers(s):
    """The three command buffers of one queue, and what is open after each."""
    s.text(20, 18, 'one queue, three command buffers submitted in order', 12, INK, bold=True)
    cbs = [('command buffer 1', ['begin "frame"', 'begin "shadows"']), ('command buffer 2', ['end', 'begin "lighting"']),
           ('command buffer 3', ['end', 'end'])]
    for k, (name, events) in enumerate(cbs):
        x = 20 + k * 245
        s.box(x, 30, 230, 70, [name] + events, 'blue', 11, bold_first=True)
        if k:
            s.arrow(x - 13, 65, x - 2, 65)
    wh = ['frame > shadows', 'frame > lighting', '(none open)']
    for k, w in enumerate(wh):
        s.text(20 + k * 245, 124, 'open after it: ' + w, 12, INK)
    s.text(20, 162, 'A region may begin in one command buffer and end in another; over the queue, every end needs one open.', 12, INK)


def labels():
    """Step 1: labels over a queue's submissions."""
    s = Svg(760, 176, 'l108-labels')
    _buffers(s)
    return s.html()


def queue():
    """Step 8: the same, with what QueueLabels makes of it."""
    s = Svg(760, 250, 'l108-queue')
    _buffers(s)
    s.text(20, 182, 'An end with none open breaks the rule (01912). The layer, when loaded, reports it at the submit; QueueLabels always.', 12, INK)
    s.text(20, 210, 'Where(): the regions open after the last command buffer the framework followed, outermost first.', 12, INK, bold=True)
    s.text(20, 230, 'After a device lost, that is where the queue had been told to be; the GPU may still have been on an earlier one.', 12, INK)
    return s.html()


def fault():
    """Step 9: a fault's address as a range, and the buffer it falls in."""
    s = Svg(760, 200, 'l108-fault')
    s.text(20, 18, 'reported 0x20010, precision 0x10: the address is somewhere in 0x20010 to 0x2001f', 12, INK, bold=True)
    scale = 720 / 0x200            # 0x20000 to 0x201ff across the figure
    s.rect(20, 50, 720, 30, 'grey')
    s.rect(20, 50, 0x100 * scale, 30, 'green')
    s.text(90, 70, "'particles': 0x20000 to 0x200ff", 11, INK)
    s.rect(20 + 0x10 * scale, 46, 0x10 * scale, 38, 'red')
    for at, label in ((0, '0x20000'), (0x100, '0x20100'), (0x200, '0x20200')):
        s.text(20 + at * scale, 98, label, 11, SOFT, {0: 'start', 0x100: 'middle'}.get(at, 'end'))
    s.text(20 + 0x10 * scale, 40, "the fault's range", 11, INK)
    s.text(20, 124, 'lower = reported & ~(precision - 1); upper = reported | (precision - 1): the specification\'s formulas.', 12, INK)
    s.text(20, 146, 'A known region overlapping the range is named; with names on the buffers, the report says which one.', 12, INK)
    s.text(20, 178, 'The course\'s GPU has no VK_EXT_device_fault: these values are made up, and no fault was read here.', 12, INK)
    return s.html()
