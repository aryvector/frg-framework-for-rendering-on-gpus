"""Lesson 127's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, COL  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l127-route')
    boxes = [(132, ['Steps 1 to 6', 'measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (218, ['Steps 8 to 14', 'App A: twins'], 'blue'), (218, ['Steps 15 to 19', 'App B: divergence'], 'green'),
             (66, ['Step 20', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def mapping():
    """Steps 1 and 8: each piece of the pipeline, and what it becomes inline."""
    s = Svg(760, 410, 'l127-mapping')
    s.text(20, 18, 'the pipeline\'s pieces, and what each becomes in one compute shader', 12, INK, bold=True)
    rows = [(['ray generation: gen.rgen', 'one invocation a launch id'], ['the compute shader', 'one invocation a pixel']),
            (['miss 0: sky.rmiss'], ['no committed hit: the sky\'s branch']),
            (['hit groups 3, 4: head, shaft', 'chosen by the geometry index'], ['the geometry index: head or shaft']),
            (['hit group 5: the backdrop', 'chosen by its record offset, 4'], ['custom index 2: the backdrop\'s branch']),
            (['ray type 1: miss 1, hit group 6', 'sbtRecordOffset 1, miss index 1'], ['a function: a second query']),
            (['the binding table: 288 bytes', 'regions, strides, records'], ['nothing: branches decide'])]
    y = 40
    for left, right in rows:
        h = 20 + 16 * len(left)
        s.box(20, y, 300, h, left, 'amber', 11, bold_first=True)
        s.arrow(322, y + h / 2, 418, y + h / 2)
        s.box(420, y, 320, h, right, 'green', 11, bold_first=len(right) > 1)
        y += h + 8
    return s.html()


def when():
    """Step 3: what each way asks for and gives."""
    s = Svg(760, 240, 'l127-when')
    s.text(20, 18, 'what each way asks for, and what it gives', 12, INK, bold=True)
    s.box(20, 40, 350, 180, ['a ray tracing pipeline', 'a stage a shader, a group a choice', 'a binding table laid out and filled',
                             'the hit shader chosen from the table', 'recursion: a hit shader traces', 'any-hit and intersection stages',
                             'callable shaders', 'its own bind point, its own trace call'], 'amber', 11, bold_first=True)
    s.box(390, 40, 350, 180, ['ray queries, inline', 'one shader of any stage', 'no groups, no table',
                              'the choice a branch in your code', 'no recursion: you loop', 'candidates decided in your loop',
                              'the query inside the work already there', 'compute, fragment, or any other stage'], 'green', 11, bold_first=True)
    return s.html()


def twins():
    """Steps 5, 10 to 14: App A's frame. Two ways to the same view, then the panel that compares them."""
    s = Svg(760, 380, 'l127-twins')
    s.text(20, 18, 'one frame of App A: the same rays two ways, then the panel', 12, INK, bold=True)
    s.box(20, 40, 340, 150, ['the pipeline: vkCmdTraceRaysKHR', 'camera.rgen: a ray a pixel', 'met nothing: miss record 0, sky.rmiss',
                             'hit: the hit record of the instance\'s', '   binding table offset: 0 floor, 1 balls',
                             'shadow ray: miss index 1, shadow.rmiss', 'timer region 1 around it'], 'amber', 11, bold_first=True)
    s.box(400, 40, 340, 150, ['inline: vkCmdDispatch of inline.comp', 'one invocation a pixel: the camera query',
                              'committed nothing: the sky branch', 'committed: the custom index chooses',
                              '   0 the floor, 1 to 3 a ball', 'shadow: a second query in a function', 'timer region 2 around it'],
          'green', 11, bold_first=True)
    s.arrow(190, 192, 190, 226)
    s.arrow(570, 192, 570, 226)
    s.box(20, 228, 340, 40, ['the pipeline\'s view, 320 x 320'], 'amber', 11, bold_first=True)
    s.box(400, 228, 340, 40, ['the inline view, 320 x 320'], 'green', 11, bold_first=True)
    s.arrow(190, 270, 330, 296)
    s.arrow(570, 270, 430, 296)
    s.box(200, 298, 360, 66, ['a barrier, then panel.comp', 'the views side by side; each pixel pair compared, counted',
                              'the strip: last frame\'s times, and the tile'], 'blue', 11, bold_first=True)
    s.text(20, 330, 'region 0 of the timer:', 10, SOFT)
    s.text(20, 344, 'the whole frame', 10, SOFT)
    return s.html()


def lanes():
    """Steps 5, 18 and 19: a subgroup of eight lanes, in order and shuffled, and its vote."""
    s = Svg(760, 300, 'l127-lanes')
    s.text(20, 18, 'one subgroup, eight lanes: what their rays meet, and how many branches it takes', 12, INK, bold=True)
    names = {'s': ('sky', 'blue'), 'f': ('floor', 'grey'), 'm': ('matte', 'red'), 't': ('striped', 'green'), 'r': ('mirror', 'purple')}
    rows = [('in order: 8 neighbouring pixels', 'sssmmmmm', ['2 branches', 'sky, matte']),
            ('shuffled: 8 rays from anywhere', 'sfmsfrsf', ['4 branches', 'sky, floor, matte, mirror'])]
    y = 46
    for title, lanes, result in rows:
        s.text(20, y, title, 11, INK, bold=True)
        for k, c in enumerate(lanes):
            name, col = names[c]
            s.box(20 + k * 62, y + 10, 56, 40, [f'lane {k}', name], col, 10, bold_first=True)
        s.arrow(520, y + 30, 548, y + 30)
        s.box(550, y + 10, 190, 40, result, 'amber', 10, bold_first=True)
        y += 92
    s.text(20, 238, 'the vote, before any lane branches: for each branch b, subgroupBallot(branch == b) gives one mask;', 11, INK)
    s.text(20, 258, 'the subgroup takes b when subgroupBallotBitCount of it is above 0. Then the switch: the subgroup', 11, INK)
    s.text(20, 278, 'runs each branch it takes, one after another, with the other lanes waiting.', 11, INK)
    return s.html()
