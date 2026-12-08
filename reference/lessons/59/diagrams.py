"""Lesson 59's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l59-route')
    boxes = [(96, ['Steps 1 to 9', 'the ideas'], 'purple'), (62, ['Step 10', 'files'], 'grey'),
             (92, ['11 to 14', 'families, infos'], 'blue'), (82, ['15, 16', 'lifecycle'], 'green'),
             (82, ['Step 17', 'timelines'], 'green'), (90, ['Step 18', 'submissions'], 'green'),
             (110, ['19, 20', 'a second queue'], 'amber'), (62, ['Step 21', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def families():
    """Steps 1 and 2: the course's one family, and the tests' made-up device of three, with what each Find picks."""
    s = Svg(760, 272, 'l59-families')
    s.text(20, 22, "the course's GPU, measured: one family, one queue", 12, INK, bold=True)
    s.box(20, 34, 330, 52, ['family 0: GRAPHICS | COMPUTE | TRANSFER', '1 queue'], 'blue', 11)
    s.text(20, 110, 'the only family a Find can answer is 0: nothing to choose', 12, INK)
    s.text(400, 22, "a made-up device (the tests' Discrete())", 12, INK, bold=True)
    rows = [('family 0', 'GRAPHICS | COMPUTE | TRANSFER, present', 'FindGraphicsFamily', 'blue'),
            ('family 1', 'COMPUTE | TRANSFER', 'FindAsyncComputeFamily', 'green'),
            ('family 2', 'TRANSFER only', 'FindTransferFamily', 'amber')]
    for k, (name, flags, finder, col) in enumerate(rows):
        y = 34 + k * 62
        s.box(400, y, 340, 52, [f'{name}: {flags}', f'{finder} picks it'], col, 11, bold_first=True)
    s.text(20, 236, 'The compute and transfer Finds prefer the family that does their work and least else, then fall back: here,', 12, INK)
    s.text(20, 256, 'to family 0 every time. Only the made-up devices of the tests can show a choice.', 12, INK)
    return s.html()


def lifecycle():
    """Steps 4 to 6: the specification's five states and the edges between them."""
    s = Svg(760, 330, 'l59-lifecycle')
    w, h, y = 130, 44, 70
    xs = {'Initial': 20, 'Recording': 210, 'Executable': 400, 'Pending': 590}
    cols = {'Initial': 'grey', 'Recording': 'blue', 'Executable': 'green', 'Pending': 'amber'}
    for name, x in xs.items():
        s.box(x, y, w, h, [name], cols[name], 12, bold_first=True)
    s.box(400, 210, w, h, ['Invalid'], 'red', 12, bold_first=True)
    for a, b, label in (('Initial', 'Recording', 'begin'), ('Recording', 'Executable', 'end'), ('Executable', 'Pending', 'submit')):
        x1, x2 = xs[a] + w, xs[b]
        s.arrow(x1 + 2, y + h / 2, x2 - 2, y + h / 2)
        s.text((x1 + x2) / 2, y + h / 2 - 8, label, 11, INK, 'middle')
    # Pending back to Executable: over the top
    s.path(f'M {590 + 40} {y} C {590 + 40} 22, {400 + 90} 22, {400 + 90} {y - 2}')
    s.text(560, 30, 'its execution completes', 11, INK, 'middle')
    # Pending to Invalid, one-time
    s.path(f'M {590 + 65} {y + h} C {590 + 65} 232, 560 232, {400 + w + 2} 232')
    s.text(640, 160, 'completes, begun with', 11, INK, 'end')
    s.text(640, 174, 'ONE_TIME_SUBMIT', 11, INK, 'end')
    # Recording and Executable to Invalid: something recorded was destroyed or freed
    s.path(f'M {210 + 65} {y + h} C {210 + 65} 180, 420 180, 430 {210 - 2}', dashed=True)
    s.path(f'M {400 + 65} {y + h} L {400 + 65} {210 - 2}', dashed=True)
    s.text(255, 150, 'something it recorded with', 11, SOFT, 'end')
    s.text(255, 164, 'was destroyed or freed', 11, SOFT, 'end')
    # reset: Invalid to Initial, along the bottom
    s.path(f'M 400 232 C 120 232, 85 200, 85 {y + h + 2}')
    s.text(150, 250, 'reset: from Invalid, and from Recording', 11, INK)
    s.text(150, 264, 'and Executable too (any state but Pending)', 11, INK)
    s.text(20, 300, "Begin on an Executable or Invalid buffer resets it first, but only if its pool has RESET_COMMAND_BUFFER;", 12, INK)
    s.text(20, 320, 'Pending to Pending is for SIMULTANEOUS_USE buffers. Neither is an edge every buffer has.', 12, INK)
    return s.html()


def timeline():
    """Step 7: the measured wait-before-signal, as a timeline's value over time."""
    s = Svg(760, 210, 'l59-timeline')
    s.line(40, 150, 730, 150)
    s.text(730, 142, 'time', 11, SOFT, 'end')
    events = [(60, 'submit: wait for 10,', 'signal 11 when done', 'value 0', 'blue'),
              (230, '200 ms later: the fill', 'has not run; word 0', 'value 0', 'grey'),
              (400, 'the host signals 10', '', 'value 10', 'amber'),
              (570, 'the fill runs, then the', 'submission signals 11', 'value 11', 'green')]
    for x, l1, l2, value, col in events:
        s.box(x, 40, 150, 52, [l1, l2] if l2 else [l1], col, 11)
        s.line(x + 75, 92, x + 75, 150, dashed=True)
        s.text(x + 75, 172, value, 12, INK, 'middle', bold=True)
    s.text(20, 200, 'The GPU waited for a value nothing had signalled yet, and nothing ran until the host raised it.', 12, INK)
    return s.html()


def submission():
    """Step 9: one submission's three lists, and the fence."""
    s = Svg(760, 200, 'l59-submission')
    cols = [(20, 'waits', ['semaphore, value', 'stages it holds back'], 'amber'),
            (270, 'command buffers', ['in the order added'], 'blue'),
            (520, 'signals', ['semaphore, value', 'stages it follows'], 'green')]
    for x, head, lines, col in cols:
        s.box(x, 30, 220, 70, [head] + lines, col, 11, bold_first=True)
    s.arrow(244, 65, 266, 65)
    s.arrow(494, 65, 516, 65)
    s.box(520, 120, 220, 40, ['the fence: the CPU waits on it'], 'grey', 11)
    s.arrow(630, 102, 630, 118)
    s.text(20, 190, 'VkSubmitInfo2 points at the three lists; a value is a timeline\'s, and a binary semaphore ignores it.', 12, INK)
    return s.html()


def type_chain():
    """Step 12: the pNext chain of a binary semaphore, and of a timeline one."""
    s = Svg(760, 228, 'l59-type-chain')
    s.text(20, 22, 'a binary semaphore', 13, INK, bold=True)
    s.box(20, 34, 230, 48, ['VkSemaphoreCreateInfo', 'pNext: your structures'], 'blue', 12, bold_first=True)
    s.arrow(252, 58, 296, 58)
    s.box(300, 34, 200, 48, ['your structures', '(an export one, say)'], 'grey', 12, bold_first=True)
    s.box(540, 34, 200, 48, ['typeStorage', 'not chained, not touched'], 'grey', 12, bold_first=True)
    s.text(20, 120, 'a timeline semaphore', 13, INK, bold=True)
    s.box(20, 132, 230, 48, ['VkSemaphoreCreateInfo', 'pNext: typeStorage'], 'blue', 12, bold_first=True)
    s.arrow(252, 156, 286, 156)
    s.box(290, 132, 220, 48, ['typeStorage: TIMELINE,', 'its starting value'], 'green', 12, bold_first=True)
    s.arrow(512, 156, 536, 156)
    s.box(540, 132, 200, 48, ['your structures', '(an export one, say)'], 'grey', 12, bold_first=True)
    s.text(20, 214, 'typeStorage is the caller\'s: the create-info points at it, so it must live until vkCreateSemaphore returns.', 12, INK)
    return s.html()
