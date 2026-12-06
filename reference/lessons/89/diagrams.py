"""Lesson 89's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l89-route')
    boxes = [(140, ['Steps 1 to 5', 'mesh pipelines'], 'purple'), (70, ['Step 6', 'the file'], 'grey'),
             (100, ['Step 7', 'support'], 'blue'), (100, ['Step 8', 'the stages'], 'blue'),
             (100, ['Step 9', 'the launch'], 'green'), (100, ['Step 10', 'maintenance4'], 'green'), (70, ['Step 11', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def pipelines():
    """Steps 1 and 8: the stages of a classic pipeline and of a mesh pipeline."""
    s = Svg(760, 190, 'l89-pipelines')
    s.text(20, 18, 'the stages of a classic pipeline, then of a mesh pipeline', 12, INK, bold=True)
    classic = [('vertex input', 'grey'), ('input assembly', 'grey'), ('vertex shader', 'blue'), ('rasterizer', 'grey'),
               ('fragment shader', 'blue')]
    mesh = [('task shader, optional', 'green'), ('mesh shader', 'green'), ('rasterizer', 'grey'), ('fragment shader', 'blue')]
    for row, (items, y) in enumerate([(classic, 34), (mesh, 110)]):
        x = 20
        w = 130 if row == 0 else 160
        for k, (name, col) in enumerate(items):
            if k:
                s.arrow(x - 12, y + 18, x - 2, y + 18)
            s.box(x, y, w, 36, [name], col, 11)
            x += w + 14
    s.text(20, 168, 'a mesh workgroup writes its own vertices and triangles: there is no vertex input to describe, no', 11, INK)
    s.text(20, 184, 'vertex shader beside it; a task workgroup, when there is one, decides how many mesh workgroups run', 11, INK)
    return s.html()


def launch():
    """Steps 2 and 9: five meshlets from a launch of 3 x 2 (renders/make.out 8-17)."""
    s = Svg(760, 210, 'l89-launch')
    s.text(20, 18, 'a launch of 3 x 2 groups for five meshlets: each group finds its number, id = x + y * 3', 12, INK, bold=True)
    for gy in range(2):
        for gx in range(3):
            i = gx + gy * 3
            col = 'blue' if i < 5 else 'red'
            s.box(20 + gx * 110, 36 + gy * 70, 100, 60, [f'group ({gx}, {gy})', f'id {i}', 'a meshlet' if i < 5 else 'past 4: exits'],
                  col, 11, bold_first=True)
    lines = ['with the early exit: five meshlets drawn',
             'without it: a sixth, from group (2, 1), id 5',
             'a launch of 5 x 1: the same five, nothing to exit',
             '',
             'SplitGroupCount makes 3 x 2 when x allows 3: rows,',
             '5 over 3 rounded up, 2; columns, 5 over 2', 'rounded up, 3']
    for k, t in enumerate(lines):
        if t:
            s.text(370, 52 + k * 22, t, 12, INK)
    return s.html()


def split():
    """Step 9: SplitGroupCount, the order of its questions, in words."""
    return flow('l89-split', [
        ('start', ['SplitGroupCount(groups, limits, taskShader)']),
        ('if', ['no groups at all?', 'nothing to launch'], ['{0, 0, 0}'], 'grey', 'exit'),
        ('do', ['take the task limits with a task shader,', 'the mesh limits without one']),
        ('if', ['an x limit of 0?', 'limits never read from a device'], ['{0, 0, 0}: no launch,', 'and no division by 0'], 'red', 'exit'),
        ('if', ['do they all fit on x?', 'no more groups than the x limit'], ['one row: {groups, 1, 1}'], 'green', 'exit'),
        ('do', ['rows: the fewest rows of at most the x limit;', 'columns: the fewest per row that cover the groups', '(both in 64 bits)']),
        ('if', ['more than one launch can hold?', 'rows past the y limit, or rows x columns', 'past the total'],
         ['{0, 0, 0}: the caller splits', 'the work into draws'], 'red', 'exit'),
        ('end', ['{columns, rows, 1}: at most rows - 1 groups', 'more than asked, each of which exits']),
    ], main_w=440, side_w=250, size=12).html()


def walk():
    """Step 10: NeedsMaintenance4's walk through the SPIR-V, in words."""
    return flow('l89-walk', [
        ('start', ['NeedsMaintenance4(spirv)']),
        ('do', ['skip the five-word header: start at word 5']),
        ('if', ['no words left?', 'the walk reached the end'], ['false: nothing found'], 'grey', 'exit'),
        ('do', ['read this instruction\'s first word:', 'its length (high 16 bits) and opcode (low 16)']),
        ('if', ['a length of 0, or past the end?', 'the stream is broken'], ['false: stop, rather than loop', 'or read past the array'], 'red', 'exit'),
        ('if', ['OpExecutionModeId of 3 words or more,', 'its mode LocalSizeId?'], ['true: maintenance4 needed'], 'green', 'exit'),
        ('do', ['move on by the length, to the next instruction;', 'then back to "no words left?"']),
    ], main_w=440, side_w=250, size=12).html()
