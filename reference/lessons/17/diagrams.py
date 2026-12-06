"""Lesson 17's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 92, 'l17-route')
    s.box(6, 22, 140, 50, ['Steps 1 to 8', 'words, ids, types'], 'purple', 11, bold_first=True)
    s.arrow(147, 47, 157, 47)
    s.box(158, 22, 140, 50, ['Steps 9 and 10', 'instructions, strings'], 'blue', 11, bold_first=True)
    s.arrow(299, 47, 309, 47)
    s.box(310, 22, 140, 50, ['Steps 11 to 13', 'facts, sizes, kinds'], 'blue', 11, bold_first=True)
    s.arrow(451, 47, 461, 47)
    s.box(462, 22, 140, 50, ['Steps 14 and 15', 'reflect, compare'], 'blue', 11, bold_first=True)
    s.arrow(603, 47, 613, 47)
    s.box(614, 22, 140, 50, ['Step 16', '37 of 37'], 'green', 11, bold_first=True)
    return s.html()


def drift():
    """The C++ struct and the GLSL block: two descriptions of the same bytes, and one changed."""
    s = Svg(760, 206, 'l17-drift')
    s.text(20, 20, 'one push block, described twice', 13, '#2D3748', bold=True)
    cards = [(20, 'C++, after a change', 'blue', [('mat4 viewProj', 'bytes 0 to 63'), ('vec4 cameraPos', 'bytes 64 to 79 (new)'),
                                                  ('vec4 lightPos', 'bytes 80 to 95'), ('vec4 lightColour', 'bytes 96 to 111')]),
             (410, 'GLSL, not changed', 'amber', [('mat4 viewProj', 'bytes 0 to 63'), ('vec4 lightPos', 'bytes 64 to 79'),
                                                  ('vec4 lightColour', 'bytes 80 to 95')])]
    for x, title, col, rows in cards:
        ink = {'blue': '#1A365D', 'amber': '#652B19'}[col]
        s.box(x, 40, 330, 110, [], col, 11)
        s.text(x + 165, 58, title, 11, ink, 'middle', bold=True)
        for k, (name, bytes_) in enumerate(rows):          # two columns, each left-aligned, so the ranges line up
            s.text(x + 24, 80 + k * 18, name, 11, ink)
            s.text(x + 150, 80 + k * 18, bytes_, 11, '#742A2A' if '(new)' in bytes_ else ink)
    s.text(20, 172, 'The shader reads bytes 64 to 79 as lightPos, which now hold the camera\'s position, and bytes 80 to 95 as', 12, '#742A2A')
    s.text(20, 190, 'lightColour, which now hold lightPos. Everything compiles, everything runs, and the lighting is wrong.', 12, '#742A2A')
    return s.html()


def stream():
    """A module: five header words, then instructions, each starting with its word count and opcode."""
    s = Svg(760, 150, 'l17-stream')
    s.text(20, 20, 'a SPIR-V module, one box for each 32-bit word: five for the header, then instructions', 13, '#2D3748', bold=True)
    x = 20
    for t in ['magic', 'version', 'generator', 'bound', '0']:
        s.box(x, 40, 72, 40, [t], 'grey', 11)
        x += 74
    s.text(20 + 5 * 74 / 2, 100, 'the header: 5 words', 11, '#4A5568', 'middle')
    x += 12
    for count, col, label in [(2, 'blue', 'count 2'), (6, 'purple', 'count 6'), (3, 'green', 'count 3')]:
        s.rect(x, 40, 24, 40, col, rx=3)                    # the first word: count and opcode
        for k in range(1, count):                           # every other word, one cell each
            s.rect(x + 26 * k, 40, 24, 40, 'grey', rx=3)
        s.text(x + 26 * count / 2 - 1, 100, label, 11, '#2D3748', 'middle')
        x += 26 * count + 8
    s.text(20, 134, 'The coloured word is each instruction\'s first: it says how many words the instruction has (Step 3).', 12, '#2D3748')
    return s.html()


def word():
    """0x0006000b split into its count and opcode."""
    s = Svg(760, 150, 'l17-word')
    s.text(20, 20, 'word 7 of the compute module: 0x0006000b', 13, '#2D3748', bold=True)
    s.box(20, 40, 340, 46, ['high 16 bits: 0x0006', 'word count 6'], 'blue', 11, bold_first=True)
    s.box(370, 40, 340, 46, ['low 16 bits: 0x000b', 'opcode 11, OpExtInstImport'], 'purple', 11, bold_first=True)
    s.text(20, 114, 'word >> 16 is the count; word & 0xFFFF is the opcode. This instruction is 6 words long: itself,', 12, '#2D3748')
    s.text(20, 132, 'its result id, and the string "GLSL.std.450" in four words, the last of them holding its 0 byte.', 12, '#2D3748')
    return s.html()


def string():
    """"main" packed into a word, lowest byte first."""
    s = Svg(760, 160, 'l17-string')
    s.text(20, 20, '"main" as SPIR-V stores it: 0x6e69616d, then a word of zeros', 13, '#2D3748', bold=True)
    for i, (hexb, ch) in enumerate([('6e', "'n'"), ('69', "'i'"), ('61', "'a'"), ('6d', "'m'")]):
        s.box(20 + i * 90, 40, 86, 46, [f'0x{hexb}', ch], 'blue', 11, bold_first=True)
    s.box(390, 40, 160, 46, ['0x00000000', 'the 0 byte, and 3 more'], 'grey', 11, bold_first=True)
    for i, label in enumerate(['byte 3: bits 31 to 24', 'byte 2: 23 to 16', 'byte 1: 15 to 8', 'byte 0: 7 to 0']):
        s.text(20 + i * 90 + 43, 102, label if i else 'byte 3: 31 to 24', 10, '#4A5568', 'middle')
    s.text(20, 130, 'Byte 0, the lowest 8 bits, is the first character. A string of exactly 4, 8 or 12 characters fills', 12, '#2D3748')
    s.text(20, 148, 'its words, so its 0 byte needs a word of its own: "main" takes two words.', 12, '#2D3748')
    return s.html()



def facts():
    """One pass: each instruction fills one table, by result id."""
    s = Svg(760, 300, 'l17-facts')
    s.text(20, 20, 'GatherSpirvFacts: one pass, each instruction to its table', 13, '#2D3748', bold=True)
    rows = [('OpName (5)', 'names[id] = "dst"', 'blue'),
            ('OpEntryPoint (15)', 'stage, entryPointName', 'purple'),
            ('OpExecutionMode (16)', 'localSize = 4, 1, 1', 'purple'),
            ('OpDecorate (71)', 'decorations[id][Binding] = 1', 'blue'),
            ('OpMemberDecorate (72)', 'memberOffsets[struct][member] = 0', 'blue'),
            ('OpType... (19 to 32)', 'types[id] = {opcode, operands}', 'green'),
            ('OpConstant (43)', 'constants[id] = 4', 'green'),
            ('OpVariable (59)', 'variables: {pointer type, id, storage}', 'amber')]
    for i, (op, table, col) in enumerate(rows):
        y = 36 + i * 32
        s.box(20, y, 220, 28, [op], col, 11)
        s.arrow(241, y + 14, 300, y + 14)
        s.box(302, y, 300, 28, [table], 'grey', 11)
    return s.html()



def ids():
    """How one storage buffer is found: the variable, its pointer, its struct, its decorations."""
    s = Svg(760, 210, 'l17-ids')
    s.text(20, 20, 'dst in the compute module: the instructions that describe it, joined by ids', 13, '#2D3748', bold=True)
    s.box(20, 40, 220, 46, ['%19 = OpVariable %18', 'StorageBuffer'], 'amber', 11, bold_first=True)
    s.arrow(241, 63, 270, 63)
    s.box(272, 40, 220, 46, ['%18 = OpTypePointer', 'StorageBuffer %17'], 'green', 11, bold_first=True)
    s.arrow(493, 63, 522, 63)
    s.box(524, 40, 216, 46, ['%17 = OpTypeStruct %16', 'the block, decorated Block'], 'green', 11, bold_first=True)
    s.box(20, 110, 220, 46, ['OpDecorate %19 Binding 1', 'OpDecorate %19 DescriptorSet 0'], 'blue', 11)
    s.arrow(130, 109, 130, 88)
    s.text(20, 184, 'The variable gives the storage class and the set and binding; its type is a pointer, and what the pointer', 12, '#2D3748')
    s.text(20, 202, 'points to is what the descriptor holds. Storage class 12, StorageBuffer: a storage buffer, set 0, binding 1.', 12, '#2D3748')
    return s.html()


def block():
    """{ vec4 a; float b; }: the size is the furthest end."""
    s = Svg(760, 170, 'l17-block')
    s.text(20, 20, 'layout(push_constant) uniform P { vec4 a; float b; }: bytes 0 to 19', 13, '#2D3748', bold=True)
    scale = 600 / 32
    s.rect(20, 44, 16 * scale - 2, 34, 'blue', rx=2)
    s.text(20 + 8 * scale, 66, 'a: vec4, Offset 0, 16 bytes', 11, '#1A202C', 'middle')
    s.rect(20 + 16 * scale, 44, 4 * scale - 2, 34, 'purple', rx=2)
    s.text(20 + 18 * scale, 66, 'b', 11, '#1A202C', 'middle')
    for b in (0, 16, 20):
        s.text(20 + b * scale, 96, str(b), 11, '#4A5568', 'middle')
    s.text(20, 128, 'b\'s Offset is 16 and a float is 4 bytes, so the block ends at 20. The size is the largest Offset plus', 12, '#2D3748')
    s.text(20, 146, 'size over all members, 20, not the last member\'s size (4).', 12, '#2D3748')
    return s.html()




def interface():
    """Vertex outputs against fragment inputs, by location."""
    s = Svg(760, 230, 'l17-interface')
    s.text(20, 20, 'ValidateStageInterface: every input needs an output at its location, of its width', 13, '#2D3748', bold=True)
    s.text(20, 46, 'vertex outputs', 12, '#2D3748', bold=True)
    s.text(420, 46, 'fragment inputs', 12, '#2D3748', bold=True)
    pairs = [('location 0: vec4 colour', 'location 0: vec4 colour', 'green', 'agree'),
             ('location 1: vec3 normal', 'location 1: vec4 normal', 'amber', 'widths differ: reported'),
             ('(nothing at 2)', 'location 2: vec2 uv', 'red', 'no output: reported'),
             ('location 3: vec4 spare', '(nothing reads it)', 'grey', 'legal: not reported')]
    for i, (a, b, col, verdict) in enumerate(pairs):
        y = 58 + i * 40
        s.box(20, y, 260, 32, [a], col if col != 'red' else 'grey', 11, dashed=a.startswith('('))
        s.arrow(281, y + 16, 418, y + 16)
        s.box(420, y, 200, 32, [b], col if col != 'grey' else 'grey', 11, dashed=b.startswith('('))
        s.text(630, y + 20, verdict, 11, '#2D3748')
    return s.html()

