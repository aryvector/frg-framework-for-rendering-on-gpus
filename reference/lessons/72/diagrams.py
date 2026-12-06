"""Lesson 72's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l72-route')
    boxes = [(150, ['Steps 1 to 6', 'stress, measured'], 'purple'), (84, ['Step 7', 'the judge'], 'grey'),
             (92, ['Step 8', 'the counts'], 'blue'), (92, ['Step 9', '100 runs'], 'blue'), (92, ['Step 10', 'the layer'], 'green'),
             (92, ['Step 11', 'twice'], 'green'), (70, ['Step 12', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def passes():
    """Step 1: the two passes over 200 values, as 4 groups of 64 (the last holds 8)."""
    s = Svg(760, 300, 'l72-passes')
    s.text(20, 18, 'the input: 200 values, 4 groups of 64, the last holding 8', 12, INK, bold=True)
    for g in range(4):
        x = 20 + g * 182
        s.box(x, 28, 170, 34, ['group ' + str(g) + (': 8 values' if g == 3 else ': 64 values')], 'grey', 12)
        s.arrow(x + 85, 64, x + 85, 84)
        s.box(x, 86, 170, 50, ['pass 1: its running', 'totals, in shared memory'], 'blue', 12)
        s.arrow(x + 85, 138, x + 85, 158)
        s.box(x, 160, 170, 34, ['total t' + str(g)], 'amber', 12)
    s.text(20, 216, 'a barrier: pass 2 reads what pass 1 wrote', 12, COL['amber'][1], bold=True)
    adds = ['+ 0', '+ t0', '+ t0 + t1', '+ t0 + t1 + t2']
    for g in range(4):
        x = 20 + g * 182
        s.box(x, 226, 170, 50, ['pass 2: group ' + str(g), adds[g]], 'green', 12, bold_first=True)
    s.text(380, 294, 'pass 2 adds the totals of the groups before, so each sum runs from the very first value', 12, INK, 'middle')
    return s.html()


def hazard():
    """Step 3: what the layer (1.4.357) checks between the passes (renders/make.out 7-18; words.out, bugs 01 and 02)."""
    s = Svg(760, 290, 'l72-hazard')
    s.text(20, 18, 'one command buffer, in recording order', 12, INK, bold=True)
    s.box(20, 30, 200, 50, ['pass 1', 'writes out and totals'], 'blue', 12, bold_first=True)
    s.box(280, 30, 200, 50, ['the barrier', 'compute writes to compute'], 'amber', 12, bold_first=True)
    s.box(540, 30, 200, 50, ['pass 2', 'reads totals; reads, writes out'], 'green', 12, bold_first=True)
    s.arrow(222, 55, 278, 55)
    s.arrow(482, 55, 538, 55)
    s.text(20, 112, 'with it: the read is after the write, and sees it', 12, INK)
    s.box(20, 124, 720, 40, ['without it (bug 01): SYNC-HAZARD-READ-AFTER-WRITE on totals, WRITE-AFTER-WRITE on out;',
                             'for totals, "No sufficient synchronization is present": no barrier covers the write'], 'red', 12)
    s.box(20, 174, 720, 40, ['waiting at the fragment stage (bug 02): the same hazards; for totals, "The current synchronization',
                             'allows ... at VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT": a barrier is there, for the fragment stage'], 'red', 12)
    s.text(20, 252, 'the sums still right, 50 runs of 50, the reported calls let through. What fits: this GPU ran pass 1 to its end first.', 12, INK)
    s.text(20, 272, 'The specification does not promise it: the layer checks the barriers against what the specification allows.', 12, INK)
    return s.html()


def twice():
    """Step 4: two recordings in one command buffer (renders/make.out 33-43; words.out, bug 06; layer 1.4.357)."""
    s = Svg(760, 210, 'l72-twice')
    s.text(20, 18, 'Record, then Record again, in one command buffer', 12, INK, bold=True)
    s.box(20, 30, 150, 50, ['recording 1', 'pass 1, pass 2'], 'blue', 12, bold_first=True)
    s.box(200, 30, 170, 50, ['its last barrier', 'to compute and host'], 'amber', 12, bold_first=True)
    s.box(400, 30, 150, 50, ['recording 2', 'pass 1 writes'], 'blue', 12, bold_first=True)
    s.arrow(172, 55, 198, 55)
    s.arrow(372, 55, 398, 55)
    s.text(580, 52, 'recording 2 waits for', 12, INK)
    s.text(580, 68, 'recording 1: clean', 12, INK)
    s.box(20, 110, 720, 56, ['its last barrier to the host only (bug 06): WRITE-AFTER-WRITE on out, WRITE-AFTER-READ on totals:',
                             'recording 2\'s pass 1 writes what recording 1\'s pass 2 wrote and read, and the only barrier',
                             'between them was to the host: "the destination stage mask as VK_PIPELINE_STAGE_2_HOST_BIT"'], 'red', 12)
    s.text(20, 196, 'run once a submission, bug 06: the layer reported nothing; each run is waited for before the next is submitted.', 12, INK)
    return s.html()


def matrix():
    """Step 6 and Step 12: which of the four tests fails on which bug, in the world "this" (renders/matrix.txt)."""
    tests = [['Step 8', 'the counts'], ['Step 9', '100 runs'], ['Step 10', 'the layer'], ['Step 11', 'twice']]
    bugs = [  # bug, in short, and the tests (0 to 3) that fail on it, from matrix.txt
        ('01', 'no barrier between the passes', {2, 3}), ('02', 'the barrier at the fragment stage', {2, 3}),
        ('03', 'the scan\'s barrier left out', {0, 1, 2, 3}), ('04', 'totals added to the old ones', {1, 3}),
        ('05', 'the groups rounded down', {0, 1, 2, 3}), ('06', 'the last barrier to the host only', {3}),
        ('07', 'the input keeps the larger value', {1}), ('08', 'too many values taken', {0}),
        ('09', 'no values give an error', {0}), ('10', 'a count of 0 recorded', {3}),
        ('11', 'a count above the capacity recorded', {3})]
    row, top = 28, 56
    s = Svg(760, top + row * len(bugs) + 40, 'l72-matrix')
    s.text(20, 22, 'the bug', 12, INK, bold=True)
    for k, (step, what) in enumerate(tests):
        s.text(400 + k * 96, 22, step, 12, INK, 'middle', bold=True)
        s.text(400 + k * 96, 40, what, 12, INK, 'middle')
    for r, (bug, what, fails) in enumerate(bugs):
        y = top + r * row
        s.text(20, y + 17, bug + ': ' + what, 12, INK)
        for k in range(len(tests)):
            caught = k in fails
            s.box(400 + k * 96 - 40, y + 2, 80, 22, ['fails' if caught else 'passes'], 'red' if caught else 'grey', 11)
    s.text(20, top + row * len(bugs) + 26, 'a red cell: the test fails on that bug, so catches it. 01, 02 and 06: only the tests with the layer; 07 to 11: one test each.', 12, INK)
    return s.html()
