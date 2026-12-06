"""Lesson 99's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
NAMES = ['normal map', 'tangents', 'alpha test', 'alpha blend', 'shadows', 'soft shadows', 'fog', 'height fog']


def route():
    s = Svg(760, 92, 'l99-route')
    boxes = [(160, ['Steps 1 to 4', 'variants, measured'], 'purple'), (80, ['Step 5', 'the file'], 'grey'),
             (100, ['Step 6', 'the rules'], 'blue'), (120, ['Step 7', 'one pipeline'], 'blue'),
             (120, ['Step 8', 'the constants'], 'green'), (90, ['Step 9', 'tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def features(name='l99-features'):
    """Step 1: the eight features, their bits, and the three kinds of rule between neighbours."""
    s = Svg(760, 232, name)
    s.text(20, 18, 'eight features, one bit each; a key is the bits of the features that are on', 12, INK, bold=True)
    w, gap, x0 = 90, 3, 12
    cols = ['blue', 'blue', 'amber', 'amber', 'green', 'green', 'purple', 'purple']
    for i, name in enumerate(NAMES):
        s.box(x0 + i * (w + gap), 34, w, 44, [f'bit {i}', name], cols[i], 11, bold_first=True)
    rules = [(0, 'normal map needs tangents', 'needs'), (2, 'each excludes the other', 'excludes'),
             (4, 'soft: only with shadows', 'onlyWith'), (6, 'height: only with fog', 'onlyWith')]
    for i, label, field in rules:
        a, b = x0 + i * (w + gap) + w / 2, x0 + (i + 1) * (w + gap) + w / 2
        s.line(a, 80, a, 96).line(a, 96, b, 96).line(b, 80, b, 96)
        s.text((a + b) / 2, 112, label, 10, INK, 'middle')
        s.text((a + b) / 2, 126, field, 10, SOFT, 'middle')
    # the key for tangents and fog
    s.text(20, 160, 'asked for tangents and fog: bits 1 and 6, the key 0b01000010 = 66', 12, INK, bold=True)
    for i in range(8):
        on = i in (1, 6)
        s.box(x0 + i * (w + gap), 172, w, 26, [f'bit {i}: {1 if on else 0}'], 'green' if on else 'grey', 11)
    s.text(20, 220, 'Valid: nothing on needs a feature that is off, and nothing on excludes one that is on.', 11, INK)
    return s.html()


def grid(name='l99-grid'):
    """Step 2: all 256 keys, columns the low four bits, rows the high four: 144 valid, 81 different pipelines."""
    def valid(k):
        return not ((k & 1) and not (k & 2)) and not ((k & 4) and (k & 8))

    def canonical(k):
        return not ((k & 32) and not (k & 16)) and not ((k & 128) and not (k & 64))
    assert sum(valid(k) for k in range(256)) == 144 and sum(valid(k) and canonical(k) for k in range(256)) == 81
    s = Svg(760, 370, name)
    s.text(20, 18, 'the 256 keys: a column for each setting of bits 0 to 3, a row for each of bits 4 to 7', 12, INK, bold=True)
    c, x0, y0 = 14, 120, 96
    s.text(20, 40, 'columns: normal map, tangents, alpha test, alpha blend, read down, bit 0 at the top', 10, SOFT)
    for col in range(16):
        for b, digit in enumerate(f'{col:04b}'[::-1]):
            s.text(x0 + col * c + (c - 2) / 2, 56 + b * 10, digit, 9, SOFT, 'middle')
    for r in range(16):
        s.text(x0 - 8, y0 + r * c + 11, f'{r:04b}'[::-1], 9, SOFT, 'end')
        for col in range(16):
            k = col | (r << 4)
            name = 'grey' if not valid(k) else ('green' if canonical(k) else 'amber')
            fill, stroke, _ = COL[name]
            s.parts.append(f'<rect x="{x0 + col * c}" y="{y0 + r * c}" width="{c - 2}" height="{c - 2}" fill="{fill}" stroke="{stroke}" stroke-width="0.8"/>')
    s.text(20, y0 + 16 * c + 22, 'rows: shadows, soft shadows, fog, height fog, labelled bit 4 first', 10, SOFT)
    lx = 380
    s.rect(lx, 100, 14, 14, 'grey', rx=2)
    s.text(lx + 22, 112, 'invalid: 7 of the 16 columns, every row', 11, INK)
    s.text(lx + 22, 128, 'a normal map without tangents, or both alpha modes', 11, SOFT)
    s.rect(lx, 144, 14, 14, 'amber', rx=2)
    s.text(lx + 22, 156, 'valid, and the same pipeline as a green key', 11, INK)
    s.text(lx + 22, 172, 'soft shadows without shadows, or height fog without fog', 11, SOFT)
    s.rect(lx, 188, 14, 14, 'green', rx=2)
    s.text(lx + 22, 200, 'a pipeline of its own: 9 columns x 9 rows', 11, INK)
    s.text(lx, 240, '256 keys', 12, INK, bold=True)
    s.text(lx, 258, 'x 3/4 (normal map without tangents)', 11, INK)
    s.text(lx, 274, 'x 3/4 (both alpha modes)  = 144 valid', 11, INK)
    s.text(lx, 290, 'x 3/4 (soft shadows without shadows)', 11, INK)
    s.text(lx, 306, 'x 3/4 (height fog without fog)  = 81 pipelines', 11, INK)
    return s.html()


def packing(name='l99-bytes'):
    """Step 3: VkBool32 data against C++ bools, and what each entry read (make.out 2-5, 10-14)."""
    assert 'the shader saw on: tangents, fog' in OUT[3]
    seen = OUT[12].split('the shader saw on: ')[1].split(', ')
    assert seen == ['normal map', 'tangents', 'alpha blend', 'shadows', 'soft shadows', 'fog'], seen
    s = Svg(760, 360, name)
    s.text(20, 18, 'right: a VkBool32 for each feature, four bytes at offset 4 x i', 12, INK, bold=True)
    b, x0 = 20, 80
    for i in range(8):
        on = i in (1, 6)
        for k in range(4):
            s.parts.append(f'<rect x="{x0 + (4 * i + k) * b}" y="30" width="{b - 1}" height="20" fill="{COL["green" if on and k == 0 else "grey"][0]}" stroke="#A0AEC0" stroke-width="0.6"/>')
            s.text(x0 + (4 * i + k) * b + b / 2, 44, '1' if on and k == 0 else '0', 10, INK, 'middle')
        s.text(x0 + 4 * i * b + 2 * b, 66, NAMES[i], 10, INK, 'middle')
    s.text(20, 44, 'bytes', 10, SOFT)
    s.text(20, 100, 'wrong: a C++ bool each, offsets 0 to 7, every entry still four bytes', 12, INK, bold=True)
    data = [0, 1, 0, 0, 0, 0, 1, 0]
    for k in range(11):
        past = k >= 8
        s.parts.append(f'<rect x="{x0 + k * b}" y="112" width="{b - 1}" height="20" fill="{COL["red" if past else ("green" if data[k] else "grey")][0]}" stroke="#A0AEC0" stroke-width="0.6"{" stroke-dasharray=\"3 2\"" if past else ""}/>')
        s.text(x0 + k * b + b / 2, 126, '?' if past else str(data[k]), 10, INK, 'middle')
    s.text(20, 126, 'bytes', 10, SOFT)
    s.text(x0 + 8 * b + 4, 148, 'past the 8 bytes', 10, '#742A2A')
    for i in range(8):
        y = 160 + i * 18
        reads = [str(data[i + k]) if i + k < 8 else '?' for k in range(4)]
        past = i + 3 >= 8
        s.rect(x0 + i * b, y, 4 * b - 2, 14, 'red' if past else 'blue', rx=2)
        on = NAMES[i] in seen
        asked = i in (1, 6)
        verdict = ('on' if on else 'off') + ('' if on == asked else ', wrongly')
        s.text(x0 + 12 * b, y + 11, f'entry {i}, {NAMES[i]}: reads {" ".join(reads)}, seen {verdict}', 10, '#742A2A' if on != asked else INK)
    s.text(20, 322, 'Here a 1 in any of its four bytes made an entry read as on. The layer reported entries 5, 6 and 7, which reach', 11, INK)
    s.text(20, 340, 'past the data; entries 0 to 4 are valid as Vulkan checks them, and read their own byte and the next three.', 11, INK)
    return s.html()


def masks():
    """Step 6: the key 0x0d against each on feature's masks, and the one-way case (sentences: renders/explain99.out)."""
    said = Path(__file__).with_name('renders').joinpath('explain99.out').read_text().splitlines()
    assert said[1:3] == ['    "normal map needs tangents, which is off"', '    "alpha test and alpha blend cannot both be on"'], said
    assert said[3].endswith('gives 1') and said[4] == '    "b and a cannot both be on"', said
    s = Svg(760, 440, 'l99-masks')
    w, gap, x0 = 76, 2, 136
    cols = ['blue', 'blue', 'amber', 'amber', 'green', 'green', 'purple', 'purple']
    key = 0x0d

    def row(y, label, bits, broken=(), n=8, ones='green'):
        s.text(12, y + 15, label, 10, INK)
        for i in range(n):
            on = bits >> i & 1
            s.box(x0 + i * (w + gap), y, w, 22, [str(on)], 'red' if i in broken else (ones if on else 'grey'), 11)

    s.text(12, 18, 'the key 0x0d = 0b00001101: normal map, alpha test and alpha blend on', 12, INK, bold=True)
    for i, name in enumerate(NAMES):
        s.box(x0 + i * (w + gap), 30, w, 44, [f'bit {i}', name], cols[i], 9, bold_first=True)
    row(82, 'the key', key)
    row(118, "normal map's needs", 1 << 1, broken=(1,))
    s.text(x0, 154, 'tangents is off in the key: "normal map needs tangents, which is off"', 11, '#742A2A')
    row(166, "alpha test's excludes", 1 << 3, broken=(3,))
    s.text(x0, 202, 'alpha blend is on in the key: "alpha test and alpha blend cannot both be on"', 11, '#742A2A')
    row(214, "alpha blend's excludes", 1 << 2, broken=(2,))
    s.text(x0, 250, 'alpha test is on, comes earlier and excludes alpha blend too: the pair was said there, not again', 11, INK)
    s.line(12, 266, 748, 266)
    s.text(12, 288, 'a rule one way only: b excludes a, a excludes nothing; the key has both on', 12, INK, bold=True)
    for i, name in enumerate('ab'):
        s.box(x0 + i * (w + gap), 298, w, 34, [f'bit {i}', name], 'blue', 10, bold_first=True)
    tx = x0 + 2 * (w + gap) + 10
    row(338, 'the key 0x3', 3, n=2)
    row(364, "a's excludes", 0, n=2)
    s.text(tx, 379, 'a has no rule: nothing is said under a', 11, INK)
    row(390, "b's excludes", 1, broken=(0,), n=2)
    s.text(tx, 405, 'a is on and does not exclude b: said under b, "b and a cannot both be on"', 11, '#742A2A')
    s.text(12, 430, 'Skipping every feature before the one at hand would say a pair once, and lose this sentence.', 11, INK)
    return s.html()


def chain():
    """Step 7: the chain c-b-a declared both ways (the test's two tables): one pass against passes until nothing clears."""
    def one_pass(only, key, order):
        cleared = []
        for i in order:
            if key >> i & 1 and only[i] and key & only[i] != only[i]:
                key &= ~(1 << i); cleared.append(i)
        return key, cleared

    tables = [('c', 'b', 'a'), ('a', 'b', 'c')]
    s = Svg(760, 250, 'l99-chain')
    s.text(12, 18, 'c only matters with b, and b only with a; the key has c and b on, and a off', 12, INK, bold=True)
    w, gap = 56, 3
    single = []
    for p, names in enumerate(tables):
        bit = {n: i for i, n in enumerate(names)}
        only = [0, 0, 0]; only[bit['c']] = 1 << bit['b']; only[bit['b']] = 1 << bit['a']
        key = 1 << bit['c'] | 1 << bit['b']
        single.append((one_pass(only, key, range(3))[0], one_pass(only, key, reversed(range(3)))[0]))
        px = 12 + p * 380; cx = px + 160
        s.text(px, 44, f'the features declared {", ".join(names)}', 11, INK, bold=True)
        for i, n in enumerate(names):
            s.box(cx + i * (w + gap), 54, w, 34, [f'bit {i}', n], 'blue', 10, bold_first=True)
        y, label, cleared, n = 96, 'the key', [], 0
        while True:
            s.text(px, y + 15, label, 10, INK)
            for i in range(3):
                s.box(cx + i * (w + gap), y, w, 22, [str(key >> i & 1)], 'red' if i in cleared else ('green' if key >> i & 1 else 'grey'), 11)
            if n and not cleared:
                break
            key, cleared = one_pass(only, key, range(3)); n += 1; y += 26
            label = f'pass {n}: clears ' + (', then '.join(names[i] for i in cleared) if cleared else 'nothing, so stop')
        assert key == 0
    # one pass alone: first to last is right only for a, b, c; last to first only for c, b, a
    assert single == [(1, 0), (0, 1 << 2)], single
    s.text(12, 218, 'One pass alone, first feature to last: right on the right, and c is left on in the left table.', 11, INK)
    s.text(12, 236, 'One pass alone, last feature to first: the other way round. Until a pass clears nothing: right in both.', 11, INK)
    return s.html()


def packing_again():
    """Step 8: Step 3's figure again, under an id of its own."""
    return packing('l99-bytes-again')
