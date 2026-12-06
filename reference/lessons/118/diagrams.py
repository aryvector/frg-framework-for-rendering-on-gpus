"""Lesson 118's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
COLS = ['#E63333', '#33CC33', '#3366E6']
NAMES = ['arrow', 'square', 'triangle']


def numbers(case, word):
    """The three sizes and three offsets of one case's line that starts with word ('sizes' or 'scratch')."""
    k = next(i for i, l in enumerate(OUT) if l.startswith(case))
    line = next(l for l in OUT[k + 1:k + 4] if l.strip().startswith(word))
    a, b = line.strip()[len(word) + 1:].split(' at ')
    sizes = [int(x) for x in a.split(', ')]
    offsets = [int(x) for x in b.split(':')[0].split(', ')]
    return sizes, offsets


def route():
    s = Svg(760, 92, 'l118-route')
    boxes = [(160, ['Steps 1 to 6', 'the memory, measured'], 'purple'), (90, ['Step 7', 'two files'], 'grey'),
             (100, ['Step 8', 'the plan'], 'blue'), (100, ['Step 9', 'its check'], 'blue'),
             (140, ['Step 10', 'building in one call'], 'blue'), (90, ['Step 11', 'the tests'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def storage():
    """Steps 2 and 3: the storage buffer's bytes, the structures planned at multiples of 256 and packed end to end."""
    s = Svg(760, 210, 'l118-storage')
    s.text(20, 18, 'one storage buffer, three structures: each at a multiple of 256, or packed end to end', 12, INK, bold=True)
    scale = 0.55
    for r, (case, title) in enumerate([('1. ', 'planned: 0, 512, 768'), ('2. ', 'end to end: 0, 320, 528')]):
        sizes, offsets = numbers(case, 'sizes')
        y = 50 + r * 64
        s.text(20, y + 15, title, 11, INK, bold=True)
        for m in range(4):
            x = 200 + m * 256 * scale
            s.line(x, y - 6, x, y + 28, dashed=True)
            s.text(x + 2, y - 8, str(m * 256), 9, SOFT)
        for k in range(3):
            x = 200 + offsets[k] * scale
            s.parts.append(f'<rect x="{x:.1f}" y="{y}" width="{sizes[k] * scale:.1f}" height="22" fill="{COLS[k]}" opacity="0.8"/>')
            s.text(x + 3, y + 15, f'{NAMES[k]} {sizes[k]}', 9, '#FFFFFF')
    s.text(20, 184, 'Dashed: multiples of 256. End to end, the square and the triangle start between them, which the layer reported', 11, INK)
    s.text(20, 200, 'for both; the picture was the same.', 11, INK)
    return s.html()


def scratch():
    """Steps 2 and 4: scratch regions for three builds, a region each in one command, one region shared in one command,
    and one region shared by three commands one at a time (make.out cases 1, 3 and 4)."""
    s = Svg(760, 268, 'l118-scratch')
    s.text(20, 18, 'scratch for three builds: a region each, or one region shared', 12, INK, bold=True)
    rows = [('1. ', 'one command,', 'a region each', 'right'), ('3. ', 'one command,', 'one region shared', 'killed by signal 11'),
            ('4. ', 'one at a time,', 'one region shared', 'right, the same picture')]
    scale = 400 / 123808
    for r, (case, how, title, outcome) in enumerate(rows):
        sizes, offsets = numbers(case, 'scratch')
        y = 44 + r * 64
        s.text(20, y + 10, how, 11, INK, bold=True)
        s.text(20, y + 25, title, 11, INK, bold=True)
        for k in range(3):
            x = 170 + offsets[k] * scale
            yy = y + (k * 7 if r else 0)
            s.parts.append(f'<rect x="{x:.1f}" y="{yy}" width="{sizes[k] * scale:.1f}" height="20" fill="{COLS[k]}" opacity="0.6" stroke="#2D3748" stroke-width="0.5"/>')
            if not r:
                s.text(x + 4, y + 34, f'{NAMES[k]} at {offsets[k]:,}', 9, SOFT)
        end = max(offsets[k] + sizes[k] for k in range(3))
        if r:
            s.text(170 + end * scale + 8, y + 12, 'arrow, square, triangle, all at 0', 9, SOFT)
            s.text(170 + end * scale + 8, y + 26, f'{end:,} bytes: {outcome}', 10, INK, bold=True)
        else:
            s.text(170 + end * scale + 8, y + 15, f'{end:,} bytes: {outcome}', 10, INK, bold=True)
    s.text(20, 238, 'In one command the three builds run together and share the same bytes, and the process was killed. One at a time,', 11, INK)
    s.text(20, 254, 'with a barrier after each, they take turns, and one region the size of the largest build was enough.', 11, INK)
    return s.html()


def check():
    """Step 9: the order ValidateAsPlan asks its questions in, and what it says."""
    s = Svg(760, 250, 'l118-check')
    s.text(20, 18, 'ValidateAsPlan: the counts first, then each build on its own, then each pair of builds', 12, INK, bold=True)
    s.box(20, 40, 190, 70, ['an offset for each build?', 'if not: said alone,', 'and nothing else'], 'amber', 11, bold_first=True)
    s.arrow(212, 75, 238, 75)
    s.box(240, 40, 240, 150, ['each build, in order', 'its structure: on a multiple of 256?',
                              'its structure: ends inside storage?', 'its scratch: on the alignment?',
                              'its scratch: ends inside scratch?', '', 'however the builds are recorded'], 'blue', 11, bold_first=True)
    s.arrow(482, 115, 508, 115)
    s.box(510, 60, 230, 110, ['each pair, i before j', 'two structures share a byte?',
                              'two scratch regions share a byte?', '(asked only when batched)'], 'green', 11, bold_first=True)
    s.text(20, 216, 'Two ranges share a byte when the later start is before the earlier end: ranges that only meet are fine.', 11, INK)
    s.text(20, 236, 'Every sentence names its builds and its bytes; nothing stops the check early but the counts.', 11, INK)
    return s.html()


def build():
    """Step 10: what Build does, in order: two refusals, then the sizes, the structure, the scratch, one waited
    submission, the address (AsBuild.hpp's "What must hold")."""
    return flow('l118-build', [
        ('start', ['Build: one structure of a type, from geometries and ranges']),
        ('if', ['the build functions missing?', 'Require (Lesson 10) says so'], ['NotSupported, logged once'], 'red', 'exit'),
        ('if', ['nothing to build?', 'no geometry, or not one range each'], ['InvalidArgument, logged once'], 'red', 'exit'),
        ('do', ['the sizes', 'the structure\'s bytes, the build\'s scratch bytes']),
        ('do', ['the structure', 'a buffer of exactly its size, the structure at 0']),
        ('do', ['the scratch', 'its size plus the alignment; its address rounded up']),
        ('do', ['one submission, waited for', 'barrier, build, barrier']),
        ('end', ['the address asked; the structure returned']),
    ], main_w=400, side_w=250, size=12,
       note='A buffer or the submission that fails: its error, as it is. The structure refused: VulkanCallFailed, logged.').html()
