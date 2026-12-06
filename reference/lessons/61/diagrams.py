"""Lesson 61's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l61-route')
    boxes = [(150, ['Steps 1 to 5', 'secondaries, measured'], 'purple'), (76, ['Step 6', 'the file'], 'grey'),
             (96, ['7, 8', 'inherit, begin'], 'blue'), (110, ['Step 9', 'the rendering'], 'green'), (96, ['Step 10', 'the queries'], 'green'),
             (86, ['Step 11', 'execute'], 'blue'), (70, ['Step 12', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def nesting():
    """Step 1: one rendering of a primary, its contents recorded on two threads as secondaries."""
    s = Svg(760, 250, 'l61-nesting')
    s.text(20, 22, 'the primary, recorded and submitted on one thread', 12, INK, bold=True)
    s.box(20, 34, 430, 44, ['vkCmdBeginRendering, flags', 'CONTENTS_SECONDARY_COMMAND_BUFFERS'], 'grey', 11)
    s.box(20, 108, 430, 34, ['vkCmdExecuteCommands(secondary 0, secondary 1)'], 'blue', 11, bold_first=True)
    s.box(20, 172, 430, 34, ['vkCmdEndRendering, then the copy out'], 'grey', 11)
    s.arrow(235, 80, 235, 106)
    s.arrow(235, 144, 235, 170)
    s.text(500, 22, 'recorded before, on two threads', 12, INK, bold=True)
    s.box(500, 40, 240, 44, ['secondary 0: thread 0, its own pool', 'columns 0 to 1, red'], 'amber', 11, bold_first=True)
    s.box(500, 166, 240, 44, ['secondary 1: thread 1, its own pool', 'columns 2 to 63, blue'], 'amber', 11, bold_first=True)
    s.arrow(498, 70, 454, 116, dashed=True)
    s.arrow(498, 180, 454, 134, dashed=True)
    s.text(20, 242, 'Recorded first, at the same time, each told the attachments it will draw into; run in order, where the primary says.', 12, INK)
    return s.html()


def inherited():
    """Steps 2 and 4: what a secondary is told, and what it is not given."""
    s = Svg(760, 230, 'l61-inherited')
    s.text(20, 22, 'told at its begin; checked at vkCmdExecuteCommands', 12, INK, bold=True)
    told = ['the colour formats, in order', 'the depth and stencil formats', 'the samples', 'the view mask',
            'which queries it may run inside']
    for k, line in enumerate(told):
        s.box(20, 34 + k * 34, 330, 28, [line], 'green', 11)
    s.text(400, 22, 'not given: the secondary sets them itself', 12, INK, bold=True)
    not_given = ['the pipeline bound (measured)', 'the viewport and scissor', 'descriptor sets, push constants',
                 'everything else set in the primary']
    for k, line in enumerate(not_given):
        s.box(400, 34 + k * 34, 340, 28, [line], 'red', 11)
    s.text(20, 216, 'The specification: "the secondary command buffer inherits no state from the primary command buffer".', 12, INK)
    return s.html()


def rendering_checks():
    """Step 9: ValidateSecondaryInRendering's checks, in order, each with when it is made and the VUID its message names."""
    rows = [(['the flags lack', 'CONTENTS_SECONDARY_COMMAND_BUFFERS'], ['always'], ['flags-06024']),
            (['the flags have any other bit'], ['always: a secondary is told 0'], ['flags-06026']),
            (['the colour attachment counts differ'], ['always'], ['colorAttachmentCount-06027']),
            (['attachment i: the colour formats differ'], ['the counts are equal, and', 'the primary\'s is not UNDEFINED'], ['imageView-06028']),
            (['the depth formats differ'], ['the primary has a depth format'], ['pDepthAttachment-06029']),
            (['the stencil formats differ'], ['the primary has a stencil format'], ['pStencilAttachment-06030']),
            (['the samples differ'], ['the primary has any attachment'], ['colour pNext-06035,', 'depth 06036, stencil 06037']),
            (['the view masks differ'], ['always'], ['viewMask-06031'])]
    rh, gap = 40, 6
    s = Svg(760, 34 + len(rows) * (rh + gap) + 50, 'l61-rendering-checks')
    cols = [(20, 295, 'the check, in this order'), (325, 228, 'made only when'), (563, 187, 'its message names')]
    for x, w, head in cols:
        s.text(x, 22, head, 12, INK, bold=True)
    for k, row in enumerate(rows):
        y = 32 + k * (rh + gap)
        for (x, w, _), lines, col in zip(cols, row, ['blue', 'grey' if row[1][0].startswith('always') else 'amber', 'red']):
            s.box(x, y, w, rh, lines, col, 11)
    y = 32 + len(rows) * (rh + gap) + 14
    s.text(20, y, 'Every row is checked, and each that holds adds its message: one run names everything to fix.', 12, INK)
    s.text(20, y + 20, 'Row 3 holding means row 4 is not made: with the counts different there is nothing to pair.', 12, INK)
    return s.html()


def query_checks():
    """Step 10: ValidateInheritedQueries, in the order the code asks."""
    return flow('l61-query-checks', [
        ('start', ['the queries the primary has active,', 'what the secondary was told, and the feature']),
        ('if', ['is no query active at all?', 'no occlusion query, no statistics'], ['no messages: nothing to inherit'], 'green', 'exit'),
        ('if', ['does the device lack inheritedQueries?', 'then no secondary may run inside a query'], ['one message, commandBuffer-00101,', 'and stop'], 'red', 'exit'),
        ('do', ['each of the three that holds adds its message:', 'an occlusion query, the secondary not told occlusion: 00102',
                'a flag of the occlusion query the secondary lacks: 00103', 'a statistic of the query the secondary lacks: 00104'], 'amber'),
        ('end', ['the messages: none when the secondary was told every query']),
    ], main_w=420, side_w=260, size=12).html()
