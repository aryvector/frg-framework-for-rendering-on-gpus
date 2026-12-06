"""Lesson 74's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l74-route')
    boxes = [(150, ['Steps 1 to 5', 'the problem, measured'], 'purple'), (80, ['Step 6', 'the file'], 'grey'),
             (100, ['Step 7', 'what is free'], 'blue'), (100, ['Step 8', 'what to evict'], 'blue'),
             (100, ['Step 9', 'which level'], 'blue'), (100, ['Step 10', 'the device'], 'green'), (70, ['Step 11', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def budget():
    """Steps 1 and 4: a budget of 400 bytes, all resident; a load of 250 more (the test file's Resident())."""
    s = Svg(760, 250, 'l74-budget')
    s.text(20, 18, 'a budget of 400 bytes, frame 1000, 2 frames in flight; a load of 250 more', 12, INK, bold=True)
    items = [('item 3', 'last used 100', 'amber'), ('item 1', 'last used 500', 'amber'), ('item 2', 'last used 998', 'amber'),
             ('item 4', 'used this frame', 'red')]
    for k, (name, when, col) in enumerate(items):
        s.box(20 + k * 160, 34, 150, 50, [name, when], col, 12, bold_first=True)
    s.text(20, 110, 'amber: not in flight, may go; red: in flight, a running frame may still read it, kept', 12, INK)
    s.text(20, 140, 'evicted, oldest first, until 250 bytes are free:', 12, INK, bold=True)
    for k, name in enumerate(['item 3', 'item 1', 'item 2']):
        s.box(20 + k * 160, 152, 150, 34, [f'{k + 1}. {name}: 100'], 'grey', 12)
    s.text(500, 174, '300 freed: enough', 12, INK)
    s.text(20, 222, 'a load of 301 would not fit: only 300 may be evicted, so nothing is, and the load is refused', 12, INK)
    s.text(20, 242, 'a load of 401 never fits: it is larger than the whole budget', 12, INK)
    return s.html()


def choose_flow():
    """Step 8: ChooseEvictions."""
    return flow('l74-choose', [
        ('start', ['room: the budget minus what is resident, 0 if that is more']),
        ('if', ['room is at least what is needed'], ['fits; evict nothing'], 'green', 'exit'),
        ('do', ['what is short: resident plus needed, minus the budget,', 'so an overspent budget has its overspend freed too']),
        ('if', ['it can never fit, or all that may be', 'evicted is less than what is short'], ['does not fit; evict nothing'], 'red', 'exit'),
        ('do', ['the items not in flight: oldest first,', 'then least wanted, then lowest id']),
        ('do', ['take them in that order until what is short is freed']),
        ('end', ['fits; evict those']),
    ], main_w=430, side_w=230, size=12).html()


def levels():
    """Step 5: the bytes of a 2048 x 2048 RGBA8 texture from each level down (renders/make.out 50-56)."""
    s = Svg(760, 230, 'l74-levels')
    s.text(20, 18, 'a 2048 x 2048 RGBA8 texture, from a level down to 1 x 1 (the bars are to scale)', 12, INK, bold=True)
    rows = [(0, 21.33), (1, 5.33), (2, 1.33), (3, 0.33), (4, 0.08)]
    for k, (level, mib) in enumerate(rows):
        y = 34 + k * 34
        s.text(20, y + 18, f'from level {level}', 12, INK)
        w = max(2.0, 500.0 * mib / 21.33)
        s.rect(120, y + 4, w, 22, 'blue' if level != 4 else 'green')
        s.text(130 + w, y + 20, f'{mib:.2f} MiB', 12, INK)
    s.text(20, 216, 'seen 100 pixels across, level 4 (128 x 128) covers it: level 0 would be 256 times the bytes', 12, INK)
    return s.html()
