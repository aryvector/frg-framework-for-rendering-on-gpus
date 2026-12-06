"""Lesson 82's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l82-route')
    boxes = [(170, ['Steps 1 to 5', 'indirect draws, measured'], 'purple'), (90, ['Step 6', 'the file'], 'grey'),
             (120, ['Step 7', 'the limits'], 'blue'), (120, ['Step 8', 'the call'], 'blue'),
             (120, ['Step 9', 'the commands'], 'green'), (90, ['Step 10', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def layout():
    """Steps 1 and 8: what vkCmdDrawIndirect reads from the buffer."""
    s = Svg(760, 268, 'l82-layout')
    s.text(20, 18, 'vkCmdDrawIndirect(cmd, buffer, offset, drawCount 3, stride): 3 commands read from the buffer', 12, INK, bold=True)
    s.rect(20, 40, 720, 40, 'grey')
    x = 20 + 40
    for k in range(3):
        s.box(x, 44, 160, 32, [f'command {k}: 16 bytes'], 'blue', 11)
        if k < 2:
            s.rect(x + 160, 44, 40, 32, 'grey', dashed=True)
        x += 200

    def bracket(a, b, y, label):   # a span under the buffer, with its name under it, from its left end
        s.line(a, y - 6, a, y, col=INK)
        s.line(a, y, b, y, col=INK)
        s.line(b, y - 6, b, y, col=INK)
        s.text(a, y + 16, label, 11, INK)
    bracket(20, 60, 92, 'offset')
    bracket(60, 260, 128, 'stride: start of one command to the start of the next, 16 or more')
    s.line(60, 80, 60, 122, dashed=True)
    s.line(260, 80, 260, 122, dashed=True)
    s.text(20, 176, 'a command: vertexCount, instanceCount, firstVertex, firstInstance, four uint32_t, as vkCmdDraw takes', 12, INK)
    s.text(20, 198, 'bytes needed: offset + stride x (drawCount - 1) + 16: the last command needs only its own size', 12, INK)
    s.text(20, 220, 'the layer\'s usual checks: these numbers and the buffer\'s usage and size, not the commands in it', 12, INK)
    s.text(20, 242, 'an indexed command (vkCmdDrawIndexedIndirect) is 20 bytes: a stride of 16 would not do for it', 12, INK)
    return s.html()


def squares():
    """Steps 2 and 9: 16 commands, firstInstance i, and the same with 0 (renders/make.out 6-11)."""
    s = Svg(760, 220, 'l82-squares')
    s.text(20, 18, 'one vkCmdDrawIndirect of 16 commands; draw i lands where gl_InstanceIndex says', 12, INK, bold=True)
    for panel, (title, everywhere) in enumerate([(['firstInstance i:', '16 squares'], True), (['firstInstance 0:', '16 squares, one place'], False)]):
        x0 = 20 + panel * 380
        s.rect(x0, 34, 160, 160, 'grey')
        for i in range(16):
            if everywhere or i == 0:
                sx, sy = x0 + 40 * (i % 4), 34 + 40 * (i // 4)
                s.rect(sx, sy, 20, 20, 'amber' if everywhere else 'red')
                if everywhere:
                    s.text(sx + 10, sy + 15, str(i), 10, INK, 'middle')
        s.text(x0 + 172, 104, title[0], 12, INK)
        s.text(x0 + 172, 122, title[1], 12, INK)
    s.text(20, 212, 'the right one is 16 draws on top of each other: the picture shows one object where there are 16', 12, INK)
    return s.html()


def gpu_written():
    """Step 4: commands written on the GPU, then drawn."""
    return flow('l82-gpu', [
        ('start', ['a compute shader writes the commands:', 'instanceCount 0 for what it culls']),
        ('do', ['a barrier: the shader\'s writes, then', 'DRAW_INDIRECT reading INDIRECT_COMMAND_READ']),
        ('do', ['vkCmdDrawIndirect of all of them: the culled ones draw nothing']),
        ('end', ['the CPU recorded one call, whatever the GPU decided']),
    ], main_w=470, side_w=200, size=12).html()


def which_rules():
    """Step 8: which rules can be broken, by the number of draws; and which command names them."""
    s = Svg(760, 350, 'l82-which')
    s.text(20, 18, 'which rules can a call break? it depends on how many draws it makes', 12, INK, bold=True)
    cols = [('no draws', 260), ('one draw', 410), ('more than one', 560)]
    for name, x in cols:
        s.box(x, 32, 140, 28, [name], 'grey', 11, bold_first=True)
    rows = [('the usage (02709)', ['can break', 'can break', 'can break']),
            ('the offset, a multiple of 4 (02710)', ['can break', 'can break', 'can break']),
            ('more than one without the feature (02718)', ['-', '-', 'can break']),
            ('above maxDrawIndirectCount (02719)', ['-', '-', 'can break']),
            ('the stride (00476; indexed 00528)', ['-', '-', 'can break']),
            ('the size, one draw (00487; indexed 00539)', ['-', 'can break', '-']),
            ('the size, more (00488; indexed 00540)', ['-', '-', 'can break'])]
    for k, (rule, cells) in enumerate(rows):
        y = 70 + k * 30
        s.text(20, y + 17, rule, 11, INK)
        for (name, x), c in zip(cols, cells):
            if c == '-':
                s.text(x + 70, y + 17, 'never', 11, SOFT, 'middle')
            else:
                s.box(x, y, 140, 24, [c], 'amber', 11)
    s.text(20, 300, 'the VUID\'s command: a command of 20 bytes is vkCmdDrawIndexedIndirect\'s, any other vkCmdDrawIndirect\'s', 12, INK)
    s.text(20, 320, 'every rule that can break is checked, and every one broken is reported: none stops the others', 12, INK)
    s.text(20, 340, 'maxDrawIndirectCount is at least 1, so no draws and one draw never break 02719', 12, INK)
    return s.html()
