"""Lesson 124's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l124-route')
    boxes = [(170, ['Steps 1 to 6', 'measured, then decided'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (130, ['Step 8', 'plan and record'], 'blue'), (100, ['Step 9', 'the check'], 'blue'),
             (100, ['Step 10', 'the hit list'], 'blue'), (90, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def block():
    """Steps 1 and 8: one instance's block, two geometries and two ray types, and which record each hit reads."""
    s = Svg(760, 270, 'l124-block')
    s.text(20, 18, 'an instance\'s block: geometry g, ray type r at offset + g x rayTypes + r', 12, INK, bold=True)
    cells = [('head, type 0', 'red'), ('head, type 1', 'blue'), ('shaft, type 0', 'green'), ('shaft, type 1', 'amber')]
    for k, (name, col) in enumerate(cells):
        s.box(40 + k * 150, 44, 140, 44, [f'record {k}', name], col, 11, bold_first=True)
    s.text(40, 112, 'geometry 0, the head: records 0 and 1', 11, INK)
    s.text(340, 112, 'geometry 1, the shaft: records 2 and 3', 11, INK)
    s.text(20, 148, 'the record = instance offset + geometry index x sbtRecordStride + sbtRecordOffset', 11, INK, bold=True)
    s.text(20, 170, 'instance offset: from the plan, in the instance record (24 bits)', 11, INK)
    s.text(20, 190, 'geometry index: the geometry\'s place in the bottom level\'s build, 0 or 1', 11, INK)
    s.text(20, 210, 'sbtRecordStride: the trace\'s, the plan\'s rayTypes, 2; sbtRecordOffset: the trace\'s, its ray type', 11, INK)
    s.text(20, 240, 'A shaft hit by a ray of type 1: 0 + 1 x 2 + 1 = record 3. Three arrows sharing the block: all at offset 0.', 11, INK)
    return s.html()


def flat():
    """Step 3: the same block traced with sbtRecordStride 1."""
    s = Svg(760, 200, 'l124-flat')
    s.text(20, 18, 'traced with sbtRecordStride 1: the shaft\'s geometry index counts one record, not two', 12, INK, bold=True)
    cells = [('head, type 0', 'red'), ('head, type 1', 'blue'), ('shaft, type 0', 'green'), ('shaft, type 1', 'amber')]
    for k, (name, col) in enumerate(cells):
        s.box(40 + k * 150, 44, 140, 44, [f'record {k}', name], col, 11, bold_first=True)
    s.arrow(110, 130, 110, 92)
    s.text(118, 128, 'head: 0 + 0 x 1 + 0 = record 0', 11, INK)
    s.arrow(260, 160, 260, 92)
    s.text(268, 158, 'shaft: 0 + 1 x 1 + 0 = record 1, the head\'s ray type 1: blue', 11, INK)
    s.text(20, 190, 'Measured: every shaft blue, every head red; layer 1.4.357 reported no error to the measuring program.', 11, INK)
    return s.html()


def short():
    """Step 5: offsets planned for one ray type, in a table of two ray types' blocks."""
    s = Svg(760, 250, 'l124-short')
    s.text(20, 18, 'blocks of four records written; offsets 0, 2 and 4 given, as if each block were two', 12, INK, bold=True)
    names = ['head r0', 'head r1', 'shaft r0', 'shaft r1']
    cols = ['red', 'blue', 'green', 'amber']
    for k in range(12):
        s.box(30 + k * 58, 44, 54, 40, [names[k % 4]], cols[k % 4], 10)
        s.text(30 + k * 58 + 27, 100, str(k), 10, SOFT, 'middle')
    s.text(760 - 30, 120, 'r0, r1: ray type 0, 1', 10, SOFT, 'end')
    s.text(30, 128, 'the second arrow, offset 2:', 11, INK, bold=True)
    s.text(30, 148, 'head, type 0: 2 + 0 x 2 + 0 = record 2, a shaft\'s: green', 11, INK)
    s.text(30, 168, 'shaft, type 0: 2 + 1 x 2 + 0 = record 4, a head\'s: red', 11, INK)
    s.text(30, 196, 'the third arrow, offset 4: records 4 and 6, a head\'s and a shaft\'s, by chance the right colours', 11, INK)
    s.text(30, 222, 'Measured: the second arrow\'s head and shaft swapped; layer 1.4.357 reported no error to the measuring program.', 11, INK)
    s.text(30, 240, 'ValidateHitPlan: they overlap.', 11, INK)
    return s.html()
