"""Lesson 19's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402


def route():
    s = Svg(760, 92, 'l19-route')
    s.box(10, 22, 196, 50, ['Steps 1 to 6', 'operations, groups, full or not'], 'purple', 11, bold_first=True)
    s.arrow(207, 47, 219, 47)
    s.box(220, 22, 90, 50, ['Step 7', 'the task'], 'grey', 11, bold_first=True)
    s.arrow(311, 47, 323, 47)
    s.box(324, 22, 180, 50, ['Steps 8 and 9', 'the reduction, in numbers'], 'blue', 11, bold_first=True)
    s.arrow(505, 47, 517, 47)
    s.box(518, 22, 120, 50, ['Step 10', 'your shader'], 'blue', 11, bold_first=True)
    s.arrow(639, 47, 651, 47)
    s.box(652, 22, 98, 50, ['Step 11', '7 and 1 checks'], 'green', 11, bold_first=True)
    return s.html()


def partfull():
    """A subgroup cut short by an edge of the triangle being drawn: the right count against the subgroup's width."""
    s = Svg(760, 300, 'l19-partfull')
    s.text(20, 20, 'a subgroup cut by a triangle\'s edge: 6 of its 8 lanes active, each with x = 0.6', 13, '#2D3748', bold=True)
    for i in range(8):
        if i < 6:
            s.box(20 + i * 90, 40, 82, 44, [f'lane {i}', 'x = 0.6'], 'blue', 11, bold_first=True)
        else:
            s.box(20 + i * 90, 40, 82, 44, [f'lane {i}', 'not active'], 'grey', 11, bold_first=True, dashed=True)
    s.box(20, 106, 180, 40, ['the active lanes, counted', '6'], 'purple', 11, bold_first=True)
    s.box(216, 106, 328, 40, ['the sum, over the active lanes', '0.6 six times: 3.6'], 'purple', 11, bold_first=True)
    s.box(560, 106, 180, 40, ['the subgroup\'s width', '8, active or not'], 'grey', 11, bold_first=True)
    s.arrow(110, 147, 160, 182)
    s.arrow(330, 147, 270, 182)
    s.arrow(430, 147, 490, 182)
    s.arrow(650, 147, 600, 182)
    s.box(60, 184, 300, 44, ['divided by the lanes counted', '3.6 / 6 = 0.6: the mean, right'], 'green', 11, bold_first=True)
    s.box(400, 184, 300, 44, ['divided by the width', '3.6 / 8 = 0.45: too dark'], 'red', 11, bold_first=True)
    s.text(20, 256, 'Lanes 6 and 7 lie across an edge of the triangle being drawn (a piece the driver cut, Step 4): they take no part.', 12, '#2D3748')
    s.text(20, 276, 'In a full subgroup the two give the same; they part only at an edge, so one check reads a pixel there, (256, 53).', 12, '#2D3748')
    return s.html()


def add():
    """subgroupAdd: every lane gives a value, every lane gets the total."""
    s = Svg(760, 234, 'l19-add')
    s.text(20, 20, 'subgroupAdd(x) across one subgroup of 8 lanes', 13, '#2D3748', bold=True)
    xs = ['0.2516', '0.2547', '0.2516', '0.2547', '0.2578', '0.2609', '0.2578', '0.2609']
    for i, v in enumerate(xs):
        s.box(20 + i * 90, 40, 82, 40, [f'lane {i}', f'x = {v}'], 'blue', 11, bold_first=True)
    s.box(20, 100, 712, 34, ['OpGroupNonUniformFAdd: ' + ' + '.join(xs) + ' = 2.05'], 'purple', 11)
    for i in range(8):
        s.box(20 + i * 90, 150, 82, 40, [f'lane {i}', 'gets 2.05'], 'green', 11, bold_first=True)
    s.text(20, 206, 'x for pixels 80 to 83 of a picture 320 wide, (pixel + 0.5) / 320: lanes 0 to 3 are two pixels across and two down', 11, '#4A5568')
    s.text(20, 222, '(Step 3), pixels 80 and 81; lanes 4 to 7 the next two, 82 and 83. The mean, 2.05 / 8 = 0.256, is close to each one.', 11, '#4A5568')
    return s.html()


def groups():
    """The course's GPU: 8 lanes, two 2x2 quads side by side."""
    s = Svg(760, 190, 'l19-groups')
    s.text(20, 20, 'one subgroup on the course\'s GPU: 8 lanes, 4 pixels across and 2 down', 13, '#2D3748', bold=True)
    ids = [[0, 1, 4, 5], [2, 3, 6, 7]]
    for r in range(2):
        for c in range(4):
            col = 'blue' if c < 2 else 'purple'
            s.box(40 + c * 60, 44 + r * 60, 56, 56, [f'lane {ids[r][c]}'], col, 11)
    s.text(100, 180, 'first quad', 11, '#2A4365', 'middle')
    s.text(220, 180, 'second quad', 11, '#44337A', 'middle')
    s.text(320, 64, 'gl_SubgroupInvocationID, measured per pixel: a quad', 12, '#2D3748')
    s.text(320, 82, 'is four lane numbers in a row; two quads make a', 12, '#2D3748')
    s.text(320, 100, 'subgroup. That is this driver\'s choice; other GPUs', 12, '#2D3748')
    s.text(320, 118, 'choose other blocks (Step 10).', 12, '#2D3748')
    s.text(320, 164, '"A few neighbouring pixels" is all this lesson assumes.', 12, '#1C4532', bold=True)
    return s.html()
