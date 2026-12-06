"""Lesson 67's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    """The lesson's steps, in two rows: the description and its objects, then the tools that use them."""
    s = Svg(760, 168, 'l67-route')
    rows = [
        (22, [(124, ['Steps 1 to 5', 'render passes'], 'purple'), (66, ['Step 6', 'the files'], 'grey'),
              (70, ['Step 7', 'uses'], 'green'), (100, ['Step 8', 'dependencies'], 'green'),
              (82, ['Step 9', 'checks'], 'green'), (86, ['Step 10', 'create info'], 'green'),
              (82, ['Step 11', 'objects'], 'green')]),
        (106, [(132, ['Step 12', 'begin, next, end'], 'blue'), (96, ['Step 13', 'a pipeline'], 'blue'),
               (100, ['Step 14', 'a secondary'], 'blue'), (112, ['Step 15', 'framebuffers'], 'blue'),
               (60, ['Step 16', 'run'], 'grey')]),
    ]
    ends = []
    for y, boxes in rows:
        x = 10
        first = None
        for k, (w, text, col) in enumerate(boxes):
            if k:
                s.arrow(x - 9, y + 25, x - 1, y + 25)
            s.box(x, y, w, 50, text, col, 11, bold_first=True)
            if first is None:
                first = x + w / 2
            last = x + w / 2
            x += w + 10
        ends.append((first, last))
    # from the last box of the first row down to the first box of the second
    s.path(f'M{ends[0][1]},{22 + 50} L{ends[0][1]},{89} L{ends[1][0]},{89} L{ends[1][0]},{104}')
    return s.html()


def structure():
    """Step 1: the render pass Lesson 67 measures."""
    s = Svg(760, 250, 'l67-structure')
    s.text(20, 20, 'one render pass: two attachments, two subpasses, two dependencies', 12, INK, bold=True)
    s.box(20, 40, 150, 50, ['attachment A', 'RGBA8, clear, store'], 'grey', 11, bold_first=True)
    s.box(20, 150, 150, 50, ['attachment B', 'RGBA8, clear, store'], 'grey', 11, bold_first=True)
    s.box(250, 40, 190, 50, ['subpass 0', 'draws A: (51, 102, 153)'], 'blue', 11, bold_first=True)
    s.box(250, 150, 190, 50, ['subpass 1', 'reads A at its pixel, writes B'], 'blue', 11, bold_first=True)
    s.box(560, 150, 180, 50, ['after the render pass', 'a copy of A and B'], 'grey', 11, bold_first=True)
    s.arrow(248, 65, 172, 65)
    s.text(180, 58, 'colour', 11, SOFT)
    s.arrow(172, 120, 248, 165)
    s.line(95, 90, 95, 120)
    s.line(95, 120, 172, 120)
    s.text(104, 136, 'input', 11, SOFT)
    s.arrow(248, 185, 172, 185)
    s.text(180, 200, 'colour', 11, SOFT)
    s.arrow(345, 92, 345, 148)
    s.text(355, 116, 'dependency: by region', 11, INK, bold=True)
    s.arrow(442, 175, 558, 175)
    s.text(452, 166, 'dependency', 11, INK, bold=True)
    s.text(452, 192, 'to EXTERNAL', 11, SOFT)
    s.text(20, 238, 'A framebuffer gives the two image views; each subpass has a pipeline made for it.', 12, INK)
    return s.html()


def derive():
    """Step 5: each attachment's uses in subpass order, and the dependencies between them."""
    s = Svg(760, 230, 'l67-derive')
    s.text(20, 20, 'each attachment\'s uses, in subpass order; an arrow: a dependency, when either use writes', 12, INK, bold=True)
    cols = [200, 380, 560]
    for k, x in enumerate(['subpass 0', 'subpass 1', 'after']):
        s.text(cols[k] + 60, 44, x, 12, INK, 'middle', bold=True)
    s.text(20, 82, 'A, stored', 12, INK, bold=True)
    s.box(cols[0], 62, 120, 32, ['colour: writes'], 'amber', 11)
    s.box(cols[1], 62, 140, 32, ['input + the store'], 'amber', 11)
    s.box(cols[2], 62, 120, 32, ['the copy'], 'grey', 11)
    s.arrow(cols[0] + 122, 78, cols[1] - 2, 78)
    s.arrow(cols[1] + 142, 78, cols[2] - 2, 78)
    s.text(20, 142, 'B, stored', 12, INK, bold=True)
    s.box(cols[1], 122, 140, 32, ['colour + the store'], 'amber', 11)
    s.box(cols[2], 122, 120, 32, ['the copy'], 'grey', 11)
    s.arrow(cols[1] + 142, 138, cols[2] - 2, 138)
    s.text(20, 188, 'Merged: 0 to 1, by region (A); 1 to EXTERNAL, not by region (A and B, their masks together).', 12, INK)
    s.text(20, 210, 'Each source keeps only its writes; each destination is the later use, store included.', 12, INK)
    return s.html()


def sequence():
    """Step 12: the three calls, around each subpass's commands."""
    s = Svg(760, 150, 'l67-sequence')
    s.text(20, 20, 'a render pass of two subpasses, recorded into one command buffer', 12, INK, bold=True)
    boxes = [(168, ['BeginRenderPass', 'pass, framebuffer, area,', 'clears; subpass 0 begins'], 'blue'),
             (120, ["subpass 0's", 'commands: inline,', 'or secondaries'], 'grey'),
             (140, ['NextSubpass', 'subpass 0 ends;', 'subpass 1 begins'], 'blue'),
             (120, ["subpass 1's", 'commands: inline,', 'or secondaries'], 'grey'),
             (130, ['EndRenderPass', 'subpass 1 ends;', 'the stores run'], 'blue')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 66, x - 1, 66)
        s.box(x, 36, w, 60, text, col, 11, bold_first=True)
        x += w + 11
    s.text(20, 120, 'Each begin says how its subpass\'s commands come: the contents, INLINE or SECONDARY_COMMAND_BUFFERS.', 12, INK)
    s.text(20, 140, 'One NextSubpass fewer than SubpassCount(), then EndRenderPass: every subpass runs (VUID 03103).', 12, INK)
    return s.html()


def pnext():
    """Step 13: what the pipeline's create info points at, without a render pass and with one."""
    s = Svg(760, 200, 'l67-pnext')
    s.text(20, 20, "the create info's pNext chain", 12, INK, bold=True)
    s.text(20, 48, 'without a render pass (Lesson 21):', 12, INK)
    s.box(20, 58, 190, 44, ['create info', 'renderPass: none'], 'blue', 11, bold_first=True)
    s.box(260, 58, 230, 44, ['VkPipelineRenderingCreateInfo', 'the formats it draws into'], 'amber', 11, bold_first=True)
    s.box(540, 58, 190, 44, ['your structures', 'or none'], 'grey', 11, bold_first=True)
    s.arrow(212, 80, 258, 80)
    s.arrow(492, 80, 538, 80)
    s.text(20, 134, 'with a render pass (this step):', 12, INK)
    s.box(20, 144, 190, 44, ['create info', 'renderPass, subpass'], 'blue', 11, bold_first=True)
    s.box(540, 144, 190, 44, ['your structures', 'or none'], 'grey', 11, bold_first=True)
    s.arrow(212, 166, 538, 166)
    s.text(375, 158, 'the render pass says the formats', 11, SOFT, 'middle')
    return s.html()


def secondary():
    """Step 14: BeginSecondary for a render pass, in order. Words, not code."""
    return flow('l67-secondary', [
        ('start', ['BeginSecondary for a render pass', 'a secondary to run inside one subpass']),
        ('if', ['No render pass given?', 'that is the other overload\'s job'], ['AssertionFailed;', 'InvalidArgument, not begun'], 'red', 'exit'),
        ('do', ["the inheritance: Lesson 61's for the queries,", 'then render pass, subpass, framebuffer']),
        ('end', ['Begin: the usage + RENDER_PASS_CONTINUE,', 'and the inheritance; its result']),
    ], main_w=420, side_w=240, size=12)


def targets():
    """Step 15: one framebuffer for each target, in the targets' order."""
    s = Svg(760, 230, 'l67-targets')
    s.text(20, 20, "TargetImages(), in order, and a framebuffer for each", 12, INK, bold=True)
    for k in range(3):
        y = 36 + 56 * k
        s.box(20, y, 170, 44, [f'target {k}', 'its view, its extent'], 'grey', 11, bold_first=True)
        s.arrow(192, y + 22, 248, y + 22)
        s.box(250, y, 250, 44, [f'framebuffer {k}', f"target {k}'s view, then the others"], 'blue', 11, bold_first=True)
    s.box(560, 92, 180, 44, ['a frame', 'its Target().Index() is 1'], 'amber', 11, bold_first=True)
    s.arrow(558, 114, 502, 114)
    s.text(20, 216, 'Offscreen there is one target; with a window, one for each swapchain image. Each framebuffer is its target\'s size.', 12, INK)
    return s.html()
