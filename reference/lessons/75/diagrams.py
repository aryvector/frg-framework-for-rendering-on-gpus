"""Lesson 75's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l75-route')
    boxes = [(140, ['Steps 1 to 6', 'addresses, measured'], 'purple'), (66, ['Step 7', 'the files'], 'grey'),
             (184, ['Steps 8 to 13', 'App A: an orrery'], 'blue'), (196, ['Steps 14 to 17', 'App B: particle soup'], 'green'),
             (84, ['Step 18', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def two_ways():
    """Step 1: a buffer through a descriptor, and through an address."""
    s = Svg(760, 210, 'l75-two-ways')
    s.text(20, 18, 'through a descriptor', 12, INK, bold=True)
    s.box(20, 28, 140, 40, ['the shader'], 'green', 12)
    s.box(200, 28, 180, 40, ['a set, bound by the CPU'], 'amber', 12)
    s.box(420, 28, 140, 40, ['the buffer'], 'blue', 12)
    s.arrow(162, 48, 198, 48)
    s.arrow(382, 48, 418, 48)
    s.text(580, 52, 'its size and type known', 12, SOFT)
    s.text(20, 104, 'through an address', 12, INK, bold=True)
    s.box(20, 114, 140, 40, ['the shader'], 'green', 12)
    s.box(200, 114, 180, 40, ['a 64-bit number'], 'grey', 12)
    s.box(420, 114, 140, 40, ['the buffer'], 'blue', 12)
    s.arrow(162, 134, 198, 134)
    s.arrow(382, 134, 418, 134)
    s.text(580, 138, 'nothing else known', 12, SOFT)
    s.text(20, 192, 'a number can be stored in a buffer: a buffer can point at another, and the shader follows it', 12, INK)
    return s.html()


def chain():
    """Steps 2, 7 and 9: the app's data, reached only by address (renders/make.out 1-5)."""
    s = Svg(760, 272, 'l75-chain')
    s.box(20, 30, 150, 50, ['push constant', 'the table\'s address'], 'amber', 12, bold_first=True)
    s.text(200, 20, 'objects: 8 of 16 bytes', 12, INK, bold=True)
    for i in range(8):
        s.box(200, 30 + i * 26, 170, 22, [f'object {i}: material {(3 * i) % 4}'], 'grey', 11)
    s.arrow(172, 55, 198, 41)
    names = ['red', 'green', 'blue', 'yellow']
    cols = ['red', 'green', 'blue', 'amber']
    s.text(470, 20, 'materials: 4 of 16 bytes', 12, INK, bold=True)
    for m in range(4):
        s.box(470, 30 + m * 46, 150, 34, [f'material {m}: {names[m]}'], cols[m], 12)
    for i in range(8):
        m = (3 * i) % 4
        s.line(372, 41 + i * 26, 468, 47 + m * 46)
    s.text(20, 262, 'each object\'s first 8 bytes are a material\'s address: the shader follows two addresses for each object', 12, INK)
    return s.html()


def stride():
    """Step 3: four vec3 points of 12 bytes, read as std430 and as scalar (renders/make.out 11-22)."""
    s = Svg(760, 200, 'l75-stride')
    s.text(20, 18, 'the bytes, as the CPU wrote them: 3 floats a point', 12, INK, bold=True)
    vals = list(range(1, 13))
    for k, v in enumerate(vals):
        col = ['blue', 'green', 'amber', 'purple'][k // 3]
        s.box(20 + k * 56, 28, 50, 28, [str(v)], col, 12)
    s.text(20, 86, 'std430: a vec3 in an array takes 16 bytes, 4 floats', 12, INK, bold=True)
    for p in range(3):
        x = 20 + p * 4 * 56
        s.rect(x, 96, 3 * 56 - 6, 22, 'grey')
        s.text(x + 80, 112, f'point {p}: {vals[4 * p]}, {vals[4 * p + 1]}, {vals[4 * p + 2]}', 11, INK, 'middle')
    s.text(20, 150, 'scalar: a vec3 takes 12 bytes, as the CPU wrote it', 12, INK, bold=True)
    for p in range(4):
        x = 20 + p * 3 * 56
        s.rect(x, 160, 3 * 56 - 6, 22, 'green')
        s.text(x + 80, 176, f'point {p}: {vals[3 * p]}, {vals[3 * p + 1]}, {vals[3 * p + 2]}', 11, INK, 'middle')
    return s.html()


BODIES = [('sun', 5), ('planet', 2), ('its moon', 7), ("moon's moon", 0), ('the last', 3)]


def pool():
    """App A, Step 9: the pool's 8 slots, the bodies in them, and the chain the next addresses make."""
    s = Svg(760, 268, 'l75-pool')
    s.text(20, 18, 'the pool: one buffer, 8 nodes of 32 bytes; slot k at the pool\'s address + 32 k', 12, INK, bold=True)
    names = {slot: name for name, slot in BODIES}
    cols = {5: 'amber', 2: 'blue', 7: 'grey', 0: 'red', 3: 'green'}
    w, x0, y0 = 92, 8, 30
    for k in range(8):
        x = x0 + k * (w + 2)
        s.box(x, y0, w, 52, [f'slot {k}', names.get(k, '(zeros)')], cols.get(k, 'grey'), 11, bold_first=True,
              dashed=k not in names)
        s.text(x + w / 2, y0 + 68, f'+{32 * k}', 11, SOFT, 'middle')
    s.text(20, 134, 'the chain, as the shaders follow it: from the pushed head, each node\'s next to the next body', 12, INK,
           bold=True)
    bw, gap, y1 = 104, 22, 150
    s.box(14, y1, 76, 44, ['pushed', 'pool + 160'], 'amber', 11, bold_first=True)
    for k, (name, slot) in enumerate(BODIES):
        x = 112 + k * (bw + gap)
        s.box(x, y1, bw, 44, [name, f'slot {slot}, +{32 * slot}'], cols[slot], 11, bold_first=True)
        s.arrow(x - gap + 2, y1 + 22, x - 2, y1 + 22)
    s.arrow(112 + 5 * (bw + gap) - gap + 2, y1 + 22, 112 + 5 * (bw + gap) - 6, y1 + 22)
    s.text(112 + 5 * (bw + gap) - 2, y1 + 26, '0', 12, INK)
    s.text(20, 222, "each arrow is a node's first 8 bytes, next: the address of the next body's node, out of the pool's",
           12, INK)
    s.text(20, 240, "order; the last body's next is 0, the end of the chain", 12, INK)
    return s.html()



def pad():
    """App A, Step 9: the buffer 15 bytes larger than the nodes, the nodes at its first multiple of 16."""
    s = Svg(760, 246, 'l75-pad')
    s.text(20, 18, 'the buffer: 8 nodes (256 bytes) and 15 spare; the nodes start at its first address that is a multiple of 16',
           12, INK, bold=True)
    x0, scale = 20, 720 / 271
    for y, start, label in [(36, 0x6cc, 'a buffer at an address ending 6cc, a multiple of 4 only:'),
                            (138, 0x700, 'a buffer at an address ending 700, a multiple of 16, as every buffer is here:')]:
        pool = (start + 15) // 16 * 16
        before, after = pool - start, start + 271 - (pool + 256)
        s.text(x0, y + 10, label, 12, INK)
        x = x0
        if before:
            s.rect(x, y + 18, before * scale - 2, 34, 'grey', dashed=True)
            x += before * scale
        s.box(x, y + 18, 256 * scale - 2, 34, ['8 nodes, 256 bytes: the pool'], 'blue', 11, bold_first=True)
        s.rect(x + 256 * scale, y + 18, after * scale - 2, 34, 'grey', dashed=True)
        s.text(x0, y + 68, f'buffer ...{start:x}', 11, SOFT)
        s.text(x + 4 if before else x0 + 130, y + 84 if before else y + 68,
               f'pool ...{pool:x} = (...{start:x} + 15) / 16 x 16: {before} bytes in', 11, INK)
        s.text(x0 + 720, y + 68, f'{after} bytes spare', 11, SOFT, 'end')
    s.text(20, 236, 'the rounding moves the start at most 15 bytes, so 256 + 15 bytes always hold the nodes', 12, INK)
    return s.html()

def handoff():
    """App A, Step 10: the vertex shader walks to its body and hands the node's address to the fragment shader."""
    s = Svg(760, 200, 'l75-handoff')
    s.box(20, 20, 150, 44, ['push constant', 'head (uint64_t)'], 'amber', 11, bold_first=True)
    s.box(210, 20, 200, 44, ['Node(push.head)', 'a cast: number to reference'], 'purple', 11, bold_first=True)
    s.arrow(172, 42, 208, 42)
    names = ['sun', 'planet', 'moon', "moon's moon", 'last']
    for k, n in enumerate(names):
        s.box(20 + k * 148, 92, 140, 34, [f'body {k}: {n}'], 'blue' if k == 2 else 'grey', 11)
        if k:
            s.arrow(20 + k * 148 - 7, 109, 20 + k * 148 - 1, 109)
    s.arrow(310, 66, 88, 90)
    s.text(20, 146, 'instance 2 follows next twice, adding each orbit to the centre; then', 12, INK)
    s.box(20, 154, 340, 34, ['vertex shader: hands on the node, as a number'], 'blue', 11)
    s.box(400, 154, 340, 34, ['fragment shader: a Node again, its colour'], 'green', 11)
    s.arrow(362, 171, 398, 171)
    return s.html()


def soup():
    """App B, Step 15: one buffer, three arrays, three addresses."""
    s = Svg(760, 200, 'l75-soup')
    s.text(20, 18, 'the soup: 131072 bytes from base, the buffer\'s first address that is a multiple of 16 (Step 9)', 12, INK,
           bold=True)
    x0, y0, total = 20, 36, 720
    parts = [('positions 0', 0, 32768, 'blue'), ('positions 1', 32768, 65536, 'blue'),
             ('colours', 65536, 131072, 'amber')]
    for name, a, b, col in parts:
        xa, xb = x0 + total * a / 131072, x0 + total * b / 131072
        s.box(xa, y0, xb - xa - 4, 44, [name, f'{(b - a) // 4096} bytes x 4096'], col, 11, bold_first=True)
        s.text(xa + 12, y0 + 60, f'+{a}', 11, SOFT)
    s.text(x0 + total - 40, y0 + 60, '131072', 11, SOFT)
    for label, off in [('base', 0), ('base + 32768', 32768), ('base + 65536', 65536)]:
        x = x0 + total * off / 131072
        s.box(x, 120, 150, 34, [label], 'purple', 11)
        s.arrow(x + 4, 118, x + 4, y0 + 46)
    s.text(20, 182, 'three addresses, each where an array starts: an array of vec2, another, an array of vec4', 12, INK)
    return s.html()


def ring():
    """App B, Step 16: frame f reads the positions the frame before wrote and writes the other array."""
    s = Svg(760, 200, 'l75-ring')
    s.text(20, 18, 'frame f reads positions SlotFor(f), writes positions SlotFor(f + 1), draws what it wrote', 12, INK,
           bold=True)
    for f in range(4):
        y = 34 + f * 38
        r, w = f % 2, (f + 1) % 2
        s.text(20, y + 20, f'frame {f}', 12, INK, bold=True)
        s.box(100, y, 150, 30, [f'reads positions {r}', ], 'blue', 11)
        s.box(300, y, 150, 30, [f'writes positions {w}'], 'green', 11)
        s.box(500, y, 230, 30, [f'draws positions {w}: time {f + 1}'], 'amber', 11)
        s.arrow(252, y + 15, 298, y + 15)
        s.arrow(452, y + 15, 498, y + 15)
    return s.html()
