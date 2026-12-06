"""Lesson 55's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l55-route')
    boxes = [(150, ['Steps 1 to 7', 'compute, measured'], 'purple'), (84, ['Step 8', 'the files'], 'grey'),
             (92, ['Step 9', 'rounding'], 'blue'), (92, ['Step 10', 'the limits'], 'blue'), (92, ['Step 11', 'the checks'], 'blue'),
             (92, ['Step 12', 'the setters'], 'green'), (70, ['Step 13', 'Build'], 'green')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def one_stage():
    """Step 1: what a graphics pipeline is made of, and the two pieces a compute pipeline keeps."""
    s = Svg(760, 230, 'l55-one-stage')
    s.text(190, 20, 'a graphics pipeline (Lesson 21)', 12, INK, 'middle', bold=True)
    s.text(570, 20, 'a compute pipeline', 12, INK, 'middle', bold=True)
    left = [['vertex input', 'and topology'], ['vertex shader', '(and others)'], ['rasterisation', 'and multisampling'],
            ['fragment shader'], ['depth, stencil', 'and blending'], ['attachment formats']]
    for k, lines in enumerate(left):
        col, row = k % 2, k // 2
        s.box(30 + col * 170, 34 + row * 54, 150, 44, lines, 'grey', 11)
    s.box(30, 200 - 4, 320, 26, ['the layout: set layouts and push-constant ranges'], 'blue', 11)
    s.box(450, 70, 240, 50, ['one compute shader', 'its entry point, its specialization'], 'green', 12, bold_first=True)
    s.box(450, 196, 240, 26, ['the layout: the same kind'], 'blue', 11)
    s.text(570, 152, 'nothing else: no fixed-function', 11, SOFT, 'middle')
    s.text(570, 168, 'hardware to configure', 11, SOFT, 'middle')
    return s.html()


def grid():
    """Step 2: a dispatch of 3 x 2 groups, each of 4 x 4 invocations, and one invocation's three numbers."""
    s = Svg(760, 250, 'l55-grid')
    cell, x0, y0 = 14, 30, 30
    for gy in range(2):
        for gx in range(3):
            gxp, gyp = x0 + gx * (4 * cell + 8), y0 + gy * (4 * cell + 8)
            s.rect(gxp - 3, gyp - 3, 4 * cell + 6, 4 * cell + 6, 'blue', 4)
            for iy in range(4):
                for ix in range(4):
                    pick = (gx, gy, ix, iy) == (1, 1, 2, 1)
                    s.rect(gxp + ix * cell + 1, gyp + iy * cell + 1, cell - 2, cell - 2, 'amber' if pick else 'grey', 2)
    s.text(x0, y0 + 2 * (4 * cell + 8) + 18, 'vkCmdDispatch(cb, 3, 2, 1): 3 x 2 groups', 12, INK)
    s.text(x0, y0 + 2 * (4 * cell + 8) + 36, 'local_size_x = 4, local_size_y = 4: 16 invocations a group', 12, INK)
    s.text(x0, y0 + 2 * (4 * cell + 8) + 54, '96 invocations in all, each running main() once', 12, INK)
    tx = 330
    s.text(tx, 44, 'the amber invocation:', 12, INK, bold=True)
    rows = [('gl_WorkGroupID', '(1, 1, 0)', 'which group'),
            ('gl_LocalInvocationID', '(2, 1, 0)', 'where in its group'),
            ('gl_WorkGroupSize', '(4, 4, 1)', 'the local size'),
            ('gl_GlobalInvocationID', '(6, 5, 0)', 'group x size + local')]
    for k, (name, value, what) in enumerate(rows):
        y = 74 + k * 30
        s.text(tx, y, name, 12, INK)
        s.text(tx + 170, y, value, 12, INK)
        s.text(tx + 250, y, what, 12, SOFT)
    s.text(tx, 210, '(1, 1, 0) x (4, 4, 1) + (2, 1, 0) = (6, 5, 0)', 12, INK)
    return s.html()


def rounding():
    """Step 3: 1000 items at 64 a group, rounded down and rounded up, measured (make.out 6-9)."""
    s = Svg(760, 210, 'l55-rounding')
    scale = 600 / 1100
    x0 = 130
    rows = [('15 groups', 960, 0, 'rounded down: 40 items never run'),
            ('16 groups', 1000, 24, 'rounded up, no bounds check: 24 words past the end written'),
            ('16 groups', 1000, 0, 'rounded up, with the bounds check: exactly the 1000')]
    for k, (label, inside, past, what) in enumerate(rows):
        y = 24 + k * 56
        s.text(20, y + 17, label, 12, INK, bold=True)
        s.rect(x0, y, 1000 * scale, 24, 'grey', 3)
        s.rect(x0, y, inside * scale, 24, 'green', 3)
        if inside < 1000:
            s.rect(x0 + inside * scale, y, (1000 - inside) * scale, 24, 'amber', 3)
        if past:
            s.rect(x0 + 1000 * scale, y, past * scale, 24, 'red', 3)
        s.text(x0, y + 40, what, 11, SOFT)
    s.line(x0 + 1000 * scale, 14, x0 + 1000 * scale, 190, dashed=True)
    s.text(x0 + 1000 * scale - 6, 200, 'item 1000, the end of the problem: the buffer goes on past it', 11, SOFT, 'end')
    return s.html()


def who_reports():
    """Step 6: which limit is checked when, and by whom, measured (make.out 13-32, 61-65)."""
    s = Svg(760, 262, 'l55-who-reports')
    s.text(20, 20, 'the limit', 12, INK, bold=True)
    s.text(300, 20, 'with the validation layer', 12, INK, bold=True)
    s.text(560, 20, 'without it', 12, INK, bold=True)
    rows = [('group count, each axis', ['when the dispatch is recorded:', '00386 to 00388'], ['not measured']),
            ('group size, each axis', ['when the pipeline is made:', '06429 to 06431'], ['nothing: VK_SUCCESS', '(the 1025 x 1 pipeline)']),
            ('invocations a group', ['when the pipeline is made: 06432'], ['nothing: VK_SUCCESS', '(the same pipeline)']),
            ('shared memory', ['when the pipeline is made: 06530'], ['nothing: VK_SUCCESS', '(32772 bytes)'])]
    for k, (limit, layer, without) in enumerate(rows):
        y = 34 + k * 52
        s.box(20, y, 250, 42, [limit], 'blue', 12)
        s.box(290, y, 250, 42, layer, 'amber', 11)
        s.box(560, y, 180, 42, without, 'grey' if k == 0 else 'red', 11)
    s.text(380, 252, 'so the framework gives the checks, for an app to call first: Steps 10 and 11', 12, INK, 'middle')
    return s.html()


def validate_flow():
    """Step 11: ValidateDispatch, every problem collected."""
    return flow('l55-validate', [
        ('start', ['ValidateDispatch(groups, localSize, limits)']),
        ('if', ['a group count above its axis\'s limit?', 'x, then y, then z'],
         ['a message for each axis above', 'its limit: the axis, the count,', 'the limit and the rule'], 'red', 'join'),
        ('if', ['a local size above its axis\'s limit?', 'x, then y, then z'],
         ['a message for each axis above', 'its limit: the axis, the size,', 'the limit and the rule'], 'red', 'join'),
        ('if', ['more invocations than a group may have?', 'the three sizes multiplied, in 64 bits'],
         ['a message: the sizes, their', 'product, the limit and the rule'], 'red', 'join'),
        ('end', ['every message, in that order:', 'none means the dispatch fits']),
    ], main_w=360, side_w=300, size=12, note='At its limit a value fits; nothing returns early.').html()


def build_flow():
    """Step 13: Build."""
    return flow('l55-build', [
        ('start', ['ComputePipelineBuilder::Build(device)']),
        ('if', ['no module given?', 'then one is made here'],
         ['from the words, or the file', '(Lesson 21\'s ModuleFor); neither', 'of them: InvalidArgument'], 'grey', 'join'),
        ('do', ['the pipeline object, marked compute (its default is graphics)']),
        ('if', ['no layout given?', 'then one is made here'],
         ['from the set layouts and the', 'push-constant ranges, and', 'owned by the pipeline'], 'grey', 'join'),
        ('do', ['the create-info, as Lesson 21 wrote it, pointing', 'at the specialization if there is one']),
        ('do', ['make the pipeline, through the cache if one was set;', 'give it its name']),
        ('end', ['one Info line: what it was built from, and how long', 'it took; a module made here is destroyed on the way out']),
    ], main_w=420, side_w=260, size=12).html()

