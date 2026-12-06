"""Lesson 128's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l128-route')
    boxes = [(170, ['Steps 1 to 6', 'the barriers, measured'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (110, ['Step 8', 'the scopes'], 'blue'), (100, ['Step 9', 'the plan'], 'blue'),
             (120, ['Step 10', 'the check'], 'blue'), (90, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def frame():
    """Steps 1, 3 and 9: two frames of four steps, what each writes and reads, and the plan's five barriers."""
    s = Svg(760, 350, 'l128-frame')
    s.text(20, 18, 'two frames, eight steps: W writes, R reads; a bar is a barrier, recorded before the step to its right', 12, INK, bold=True)
    x0, w = 130, 76
    names = [('0', 'copy'), ('1', 'build'), ('2', 'fragment'), ('3', 'compute'),
             ('4', 'copy'), ('5', 'build'), ('6', 'fragment'), ('7', 'compute')]
    cols = ['grey'] * 8
    for k, (n, name) in enumerate(names):
        s.box(x0 + k * w + 4, 34, w - 8, 40, [f'step {n}', name], cols[k], 11, bold_first=True)
    s.text(x0 + 2 * w, 92, 'frame 1', 11, SOFT, 'middle')
    s.text(x0 + 6 * w, 92, 'frame 2', 11, SOFT, 'middle')
    rows = [('instance buffer', {0: 'W', 1: 'R', 4: 'W', 5: 'R'}), ('top level', {1: 'W', 2: 'R', 3: 'R', 5: 'W', 6: 'R', 7: 'R'})]
    for r, (label, marks) in enumerate(rows):
        y = 112 + r * 40
        s.text(20, y + 20, label, 11, INK, bold=True)
        s.rect(x0, y, 8 * w, 30, 'grey')
        for k, m in marks.items():
            s.box(x0 + k * w + 22, y + 3, w - 44, 24, [m], 'red' if m == 'W' else 'blue', 12, bold_first=True)
    bars = [(1, 'B1'), (2, 'B2'), (4, 'B3'), (5, 'B4'), (6, 'B5')]
    for step, name in bars:
        x = x0 + step * w
        s.line(x, 102, x, 196, col='#C53030')
        s.text(x, 212, name, 11, '#C53030', 'middle', bold=True)
    notes = ['B1, before step 1: TRANSFER, TRANSFER_WRITE to BUILD, SHADER_READ (the build reads the copy)',
             'B2, before step 2: BUILD, AS_WRITE to FRAGMENT | COMPUTE, AS_READ (both queries, one barrier)',
             'B3, before step 4: BUILD | TRANSFER, TRANSFER_WRITE to TRANSFER, TRANSFER_WRITE (the build read it; the copy before)',
             'B4, before step 5: the reads since, the copy and the build before, to BUILD, AS_WRITE | SHADER_READ',
             'B5, before step 6: as B2, for the second frame']
    for k, t in enumerate(notes):
        s.text(20, 238 + k * 18, t, 11, INK)
    s.text(20, 328, 'BUILD: ACCELERATION_STRUCTURE_BUILD; AS_READ, AS_WRITE: ACCELERATION_STRUCTURE_READ, _WRITE', 10, SOFT)
    s.text(20, 342, 'FRAGMENT, COMPUTE: FRAGMENT_SHADER, COMPUTE_SHADER', 10, SOFT)
    return s.html()


def hazards():
    """Step 2: the three hazards, and what the barrier between the two steps must name."""
    s = Svg(760, 250, 'l128-hazards')
    s.text(20, 18, 'two steps touch one resource, at least one of them writing: one barrier between them, recorded after the first', 12, INK, bold=True)
    panels = [('read after write', 'build, then a query', ['source: the write\'s', 'stage and access', 'destination: the read\'s', 'stage and access'], 'a memory dependency', 'blue'),
              ('write after read', 'a query, then a rebuild', ['source: the read\'s', 'stage', 'destination: the write\'s', 'stage'], 'an execution dependency', 'green'),
              ('write after write', 'a copy, then a copy', ['source: the first write\'s', 'stage and access', 'destination: the second\'s', 'stage and access'], 'a memory dependency', 'amber')]
    for k, (title, example, lines, kind, col) in enumerate(panels):
        x = 20 + k * 245
        s.box(x, 36, 230, 150, [title, example, ''] + lines, col, 11, bold_first=True)
        s.text(x + 115, 206, kind, 11, INK, 'middle', bold=True)
    s.text(20, 238, 'Only the stages a barrier names are in its access scope: BUILD to RAY_TRACING_SHADER does not reach a fragment shader.', 11, INK)
    return s.html()


def scopes():
    """Step 8: how each step reads and writes each resource."""
    s = Svg(760, 330, 'l128-scopes')
    s.text(20, 18, 'ReadScope and WriteScope: each step, each resource; a blank is an empty scope', 12, INK, bold=True)
    x = [20, 155, 350, 548]
    heads = ['step', 'instance buffer', 'bottom levels', 'top level']
    for k, h in enumerate(heads):
        s.text(x[k] + 4, 46, h, 11, INK, bold=True)
    rows = [('WriteInstances', ['W: TRANSFER, TRANSFER_WRITE', '', '']),
            ('BuildBlas', ['', 'W: BUILD, AS_WRITE', '']),
            ('BuildTlas', ['R: BUILD, SHADER_READ', 'R: BUILD, AS_READ', 'W: BUILD, AS_WRITE']),
            ('UpdateTlas', ['R: BUILD, SHADER_READ', 'R: BUILD, AS_READ', 'R: BUILD, AS_READ; W: AS_WRITE']),
            ('TraceFromFragment', ['', 'R: FRAGMENT_SHADER, AS_READ', 'R: FRAGMENT_SHADER, AS_READ']),
            ('TraceFromCompute', ['', 'R: COMPUTE_SHADER, AS_READ', 'R: COMPUTE_SHADER, AS_READ']),
            ('TraceFromPipeline', ['', 'R: RAY_TRACING_SHADER, AS_READ', 'R: RAY_TRACING_SHADER, AS_READ'])]
    for r, (step, cells) in enumerate(rows):
        y = 58 + r * 34
        s.rect(20, y, 720, 28, 'grey' if r % 2 else 'blue')
        s.text(x[0] + 6, y + 18, step, 11, INK, bold=True)
        for k, c in enumerate(cells):
            s.text(x[k + 1] + 4, y + 18, c, 10, INK)
    s.text(20, 312, 'BUILD: ACCELERATION_STRUCTURE_BUILD; AS_READ, AS_WRITE: ACCELERATION_STRUCTURE_READ, _WRITE', 10, SOFT)
    return s.html()


def plan():
    """Step 9: what the plan does at each step, for each resource."""
    return flow('l128-plan', [
        ('start', ['for each step i, in order']),
        ('do', ['first its reads, the top level first; each one after the resource\'s last write:', 'join the latest barrier since that write, up to step i,',
                'or add one before step i; its source gains the write\'s scope, its destination the read\'s']),
        ('do', ['then its writes; each one after reads or a write of the resource:', 'the barrier before step i; its source gains the readers\' stages',
                'and the last write\'s scope, its destination the write\'s'], 'green'),
        ('do', ['last, remember: a write becomes the last write and forgets', 'the readers; a read adds its stage to the readers since;', 'then the next step, from the top'], 'grey'),
        ('end', ['the barriers, in step order']),
    ], main_w=600, side_w=100, size=12)


def check():
    """Steps 5 and 10: one hazard from step a to step b, and the sentence that ends it."""
    return flow('l128-check', [
        ('start', ['one hazard, step a to step b:', 'src, the first side; dst, the second']),
        ('if', ['one barrier after a, up to b, names', 'src\'s and dst\'s stages and accesses?'], ['covered: nothing to say', '(a write after a read: stages only)'], 'green', 'exit'),
        ('if', ['no barrier between a and b at all?', 'none recorded after a, up to b'], ['", with no barrier between them"'], 'red', 'exit'),
        ('if', ['none names both sides\' stages?', 'some barriers, no stages match'], ['one names dst\'s stage: ", but no barrier', 'between them waits for " src\'s stage;', 'else ": it runs in " dst\'s stage', '", which no barrier between them names"'], 'red', 'exit'),
        ('end', ['": the barrier has the stages but not', 'the access, " src\'s access " to " dst\'s'], 'red'),
    ], main_w=340, side_w=330, size=12)
