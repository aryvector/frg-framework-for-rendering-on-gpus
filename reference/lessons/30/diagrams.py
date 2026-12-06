"""Lesson 30's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'


def route():
    s = Svg(760, 92, 'l30-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 8', 'sets, layouts, pools, measured'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 223, 47)
    s.box(224, 22, 100, 50, ['Step 9', 'two files'], 'grey', 11, bold_first=True)
    s.arrow(325, 47, 337, 47)
    s.box(338, 22, 140, 50, ['Steps 10 to 16', 'the layout'], 'blue', 11, bold_first=True)
    s.arrow(479, 47, 491, 47)
    s.box(492, 22, 160, 50, ['Steps 17 to 19', 'pools and sets'], 'blue', 11, bold_first=True)
    s.arrow(653, 47, 665, 47)
    s.box(666, 22, 84, 50, ['Step 20', 'the tests'], 'green', 11, bold_first=True)
    return s.html()


def ask():
    """What the shader's one line says, and the set layout binding that answers it, field by field."""
    s = Svg(760, 250, 'l30-ask')
    s.text(20, 22, "fill.comp's declaration, and the set layout's binding that must say the same", 13, INK, bold=True)
    s.box(20, 40, 330, 150, ['the shader (fill.comp)', '`layout(set = 0, binding = 0)`', '`buffer Out { uint v[]; } outBuf;`',
                             'outBuf is not an array', 'in a compute shader'], 'grey', 12, bold_first=True)
    s.box(410, 40, 330, 150, ['the set layout of set 0', 'binding 0', 'type VK_DESCRIPTOR_TYPE_STORAGE_BUFFER', 'count 1',
                              'stages VK_SHADER_STAGE_COMPUTE_BIT'], 'blue', 12, bold_first=True)
    # one arrow from each line on the left to the field it decides on the right: lines 2 to 5 of both boxes, whose
    # text is centred 16 px apart at 99, 115, 131 and 147 (Svg.box: 5 lines of 12 px in a box from 40 to 190)
    for y in (99, 115, 131, 147):
        s.arrow(352, y, 408, y)
    s.text(20, 214, 'set 0: the first set layout of the pipeline layout. binding 0: a binding of that set layout.', 12, INK)
    s.text(20, 234, 'buffer: a storage buffer. The stage: the shader that reads it. Each must agree (Step 3).', 12, INK)
    return s.html()


def path():
    """The objects between a buffer and the shader that reads it, made once and per use."""
    s = Svg(760, 310, 'l30-path')
    s.text(20, 22, 'made once, when the pipeline is made', 13, INK, bold=True)
    s.box(20, 36, 210, 54, ['DescriptorSetLayout', 'what is in each binding'], 'blue', 12, bold_first=True)
    s.arrow(231, 63, 263, 63)
    s.box(264, 36, 220, 54, ['pipeline layout', 'set layouts, in set order'], 'blue', 12, bold_first=True)
    s.arrow(485, 63, 517, 63)
    s.box(518, 36, 222, 54, ['pipeline', 'the shader, compiled for them'], 'blue', 12, bold_first=True)
    s.text(20, 128, 'made for each use of the resources', 13, INK, bold=True)
    s.box(20, 142, 160, 54, ['descriptor pool', 'room for sets'], 'amber', 12, bold_first=True)
    s.arrow(181, 169, 207, 169)
    s.box(208, 142, 170, 54, ['descriptor set', 'allocated by layout'], 'amber', 12, bold_first=True)
    s.arrow(379, 169, 405, 169)
    s.box(406, 142, 160, 54, ['written', 'the buffer, Lesson 31'], 'grey', 12, bold_first=True, dashed=True)
    s.arrow(567, 169, 593, 169)
    s.box(594, 142, 146, 54, ['bound', 'then the dispatch'], 'grey', 12, bold_first=True, dashed=True)
    s.path('M 125 91 L 125 112 L 293 112 L 293 141', dashed=True)
    s.text(300, 106, 'the set is allocated with the set layout', 11, SOFT)
    s.text(20, 232, 'Solid boxes are the five objects; dashed ones are what is done with the set. The set layout is in', 12, INK)
    s.text(20, 252, 'both rows: the pipeline is compiled for it, and every set is made from it. This lesson builds the set', 12, INK)
    s.text(20, 272, 'layout, the pool and the set; Lesson 21 already made the pipeline layout from the set layouts given', 12, INK)
    s.text(20, 292, 'to its builder; Lesson 31 writes the set. The tests bind it by hand.', 12, INK)
    return s.html()


def pool():
    """A pool's two budgets, and what the course's GPU did when they were spent."""
    s = Svg(760, 216, 'l30-pool')
    s.text(20, 22, 'a pool made with maxSets 2 and 10 storage buffers, asked for three one-buffer sets', 13, INK, bold=True)
    s.box(20, 40, 250, 120, ['the pool', 'maxSets 2', '10 storage buffer descriptors'], 'amber', 12, bold_first=True)
    for i, (label, col) in enumerate([('set 1: result 0', 'green'), ('set 2: result 0', 'green'), ('set 3: result 0', 'red')]):
        y = 40 + i * 42
        s.box(330, y, 190, 34, [label], col, 12)
        s.arrow(271, 100, 328, y + 17)
    s.box(560, 40, 180, 118, ['set 3 is past maxSets:', 'Vulkan allows the call', 'to fail, does not require', 'it, and the validation', 'layer says nothing'],
          'grey', 11)
    s.text(20, 192, "The course's GPU handed out the third set anyway (Step 5).", 12, INK)
    return s.html()


def merge():
    """Two stages' reflections of set 0 become one description, a binding number once."""
    s = Svg(760, 230, 'l30-merge')
    s.text(20, 22, 'AddFromReflection, called for the vertex shader and then for the fragment shader', 13, INK, bold=True)
    s.box(20, 40, 300, 60, ['the vertex shader, set 0', 'binding 0: uniform buffer'], 'grey', 12, bold_first=True)
    s.box(20, 120, 300, 76, ['the fragment shader, set 0', 'binding 0: uniform buffer',
                             'binding 1: combined image sampler'], 'grey', 12, bold_first=True)
    s.box(420, 56, 320, 116, ['one description', 'binding 0: uniform buffer,', 'stages VERTEX | FRAGMENT',
                             'binding 1: combined image sampler,', 'stages FRAGMENT'], 'blue', 12, bold_first=True)
    s.arrow(321, 70, 418, 92)
    s.arrow(321, 158, 418, 140)
    s.text(420, 196, 'binding 0 was there already: its stages grow', 11, SOFT)
    s.text(420, 214, 'binding 1 was not: added (VUID 00279: once each)', 11, SOFT)
    return s.html()
