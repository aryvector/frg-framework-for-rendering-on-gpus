"""Lesson 101's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l101-route')
    boxes = [(160, ['Steps 1 to 5', 'two ways, measured'], 'purple'), (70, ['Step 6', 'the file'], 'grey'),
             (90, ['Step 7', 'support'], 'blue'), (110, ['Step 8', 'parts and links'], 'blue'),
             (110, ['Step 9', 'shader objects'], 'green'), (100, ['Step 10', 'every state'], 'green'), (60, ['Step 11', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def two_ways():
    """Step 1: a pipeline built whole, linked from parts, or no pipeline at all."""
    s = Svg(760, 300, 'l101-ways')
    s.text(20, 20, 'built whole: every shader compiled again in every pipeline', 12, INK, bold=True)
    s.box(20, 30, 350, 40, ['vertex input + vertex shader + fragment shader + output'], 'grey', 11)
    s.text(384, 54, 'one pipeline per combination', 12, INK)
    s.text(20, 100, 'a pipeline library: four parts, each built once, linked per combination', 12, INK, bold=True)
    parts = [('vertex input', 'grey'), ('pre-rasterization', 'blue'), ('fragment shader', 'blue'), ('fragment output', 'grey')]
    for k, (name, col) in enumerate(parts):
        s.box(20 + k * 130, 110, 120, 36, [name], col, 11)
    s.arrow(540, 128, 570, 128)
    s.box(572, 110, 160, 36, ['linked pipeline'], 'green', 11)
    s.text(20, 186, 'shader objects: no pipeline at all', 12, INK, bold=True)
    s.box(20, 196, 150, 40, ['vertex shader object'], 'blue', 11)
    s.box(180, 196, 160, 40, ['fragment shader object'], 'blue', 11)
    s.text(350, 212, 'bound one stage at a time; every state a', 12, INK)
    s.text(350, 230, 'pipeline would have fixed is set by commands', 12, INK)
    s.text(20, 280, 'All three drew the same 200 pixels of triangle A (Steps 2 and 4).', 12, INK)
    return s.html()


def states():
    """Steps 3 and 10: the states a draw with shader objects needs, and which depend on others (layer 1.4.357)."""
    s = Svg(760, 430, 'l101-states')
    s.text(20, 18, 'needed here, and the layer said so (Step 3: each one missing gave its VUID)', 12, INK, bold=True)
    always = ['viewport', 'scissor', 'rasterizer discard', 'cull mode', 'depth test', 'stencil test', 'depth bias',
              'primitive restart', 'topology', 'polygon mode', 'samples', 'sample mask', 'alpha to coverage',
              'blend enable', 'write mask', 'vertex input']
    for k, name in enumerate(always):
        x = 20 + (k % 4) * 182
        y = 30 + (k // 4) * 34
        s.box(x, y, 174, 28, [name], 'blue', 11)
    s.text(20, 182, 'needed here by the specification, but the layer said nothing when missing', 12, INK, bold=True)
    s.box(20, 194, 260, 40, ['front face', 'whenever the rasterizer is on (07841)'], 'red', 11)
    s.text(20, 262, 'needed only when another value or a feature asks for it', 12, INK, bold=True)
    deps = [('depth write', 'depth test on (07844)'), ('depth compare op', 'depth test on (07845)'),
            ('stencil op', 'stencil test on (07848)'), ('blend equation', 'blending on (10864)'),
            ('depth bounds test', 'its feature on (07846)'), ('depth clamp, alpha to one', 'their features on')]
    for k, (name, why) in enumerate(deps):
        s.box(20 + (k % 4) * 182, 274 + (k // 4) * 48, 174, 40, [name, why], 'grey', 11)
    s.text(20, 392, 'FRG records all of them: a value not needed costs a command, a value missing is an error,', 12, INK)
    s.text(20, 412, 'and the layer\'s silence is not the rule. Depth clamp and alpha to one only on a device made with them.', 12, INK)
    return s.html()


def create_pair():
    """Step 9: what each of the two shaders is told, the one creation call, and the five stages Bind fills (in words:
    the held parts carry the lines)."""
    s = Svg(760, 320, 'l101-pair')
    s.box(20, 20, 330, 92, ['the vertex shader', 'told that the fragment shader follows it', 'its SPIR-V and entry point',
                            "the layout's push constants and sets"], 'blue', 11, bold_first=True)
    s.box(400, 20, 330, 92, ['the fragment shader', 'told that nothing follows it', 'its SPIR-V and entry point',
                             'the same push constants and sets'], 'blue', 11, bold_first=True)
    s.arrow(185, 114, 330, 152)
    s.arrow(565, 114, 420, 152)
    s.box(250, 154, 260, 40, ['one creation call for both', 'on failure, what was made is destroyed'], 'amber', 11)
    s.text(20, 218, 'linked or not, the two are made together; linked, each is marked to be linked with the other.', 12, INK)
    s.text(20, 250, 'Bind: one command fills five stages', 12, INK, bold=True)
    stages = [('vertex', 'the pair\'s vertex shader', 'green'), ('fragment', 'its fragment shader', 'green'),
              ('tess. control', 'nothing', 'grey'), ('tess. evaluation', 'nothing', 'grey'), ('geometry', 'nothing', 'grey')]
    for k, (stage, shader, col) in enumerate(stages):
        s.box(20 + k * 146, 262, 138, 40, [stage, shader], col, 10, bold_first=True)
    return s.html()


def library():
    """Steps 4 and 8: 3 vertex shaders x 3 fragment shaders (renders/make.out 82-85): each link takes one of each,
    and the one vertex input and the one output."""
    s = Svg(760, 300, 'l101-library')
    s.box(20, 20, 150, 30, ['vertex input (one)'], 'grey', 11)
    s.box(20, 58, 150, 30, ['output (one)'], 'grey', 11)
    s.text(20, 112, 'both in every link', 11, SOFT)
    for j in range(3):
        s.box(330 + j * 140, 20, 130, 30, [f'fragment shader {j + 1}'], 'blue', 11)
    for i in range(3):
        y = 66 + i * 44
        s.box(190, y, 130, 36, [f'vertex shader {i + 1}'], 'blue', 11)
        for j in range(3):
            s.box(330 + j * 140, y, 130, 36, [f'link: vertex {i + 1}', f'+ fragment {j + 1}'], 'green', 10)
    s.text(20, 222, '8 parts, each built once: the vertex input, 3 vertex shaders, 3 fragment shaders, the output.', 12, INK)
    s.text(20, 242, '9 pipelines linked, one per cell; vertex shader 2, say, is in the three links of its row.', 12, INK)
    s.text(20, 270, 'Built whole, the same 9 would each compile their two shaders: 18 compilations, not 6.', 12, INK)
    return s.html()
