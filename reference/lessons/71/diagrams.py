"""Lesson 71's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l71-route')
    boxes = [(150, ['Steps 1 to 6', 'detectors, measured'], 'purple'), (84, ['Step 7', 'the files'], 'grey'),
             (176, ['Steps 8 to 13', 'App A, the meter'], 'blue'), (176, ['Steps 14 to 20', 'App B, the lanterns'], 'green'),
             (104, ['Step 21', 'run, both ways'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def trial():
    """Steps 1 and 2: one group of the measuring program's detector, in words."""
    s = flow('l71-trial', [
        ('start', ['lane 0 sets the count to 0', 'then a barrier every lane reaches']),
        ('do', ['publish: each lane\'s cell gets its number plus the trial\'s', 'the subject\'s write, stamped with the trial'], 'blue'),
        ('do', ['barrier', 'the subject\'s: every value published'], 'amber'),
        ('do', ['read the next lane\'s cell: its number plus the trial\'s?', 'if not: add 1 to the count, atomically'], 'blue'),
        ('do', ['barrier', 'the detector\'s own: every read before the next publish'], 'amber'),
        ('end', ['after 200 trials: a barrier; then lane 0 writes the verdict']),
    ], main_w=470, side_w=240, size=12)
    # The loop: from the detector's own barrier back to the next trial's publish (boxes at y 80 and 326, 48 high).
    s.path('M490,350 L560,350 L560,104 L492,104')
    s.text(572, 222, 'next trial', 12, INK, bold=True)
    s.text(572, 240, '(200 in all)', 12, INK)
    return s.html()


def stamp():
    """Step 3: why each value is stamped with its trial."""
    s = Svg(760, 170, 'l71-stamp')
    s.text(20, 20, 'in trial 5, the neighbour\'s cell read before it is published: what the read finds', 12, INK, bold=True)
    s.box(20, 36, 220, 50, ['stamped', 'last trial\'s value: other + 4'], 'green', 12, bold_first=True)
    s.box(270, 36, 220, 50, ['the right value', 'other + 5'], 'blue', 12, bold_first=True)
    s.text(500, 66, 'differ: counted', 12, INK, bold=True)
    s.box(20, 100, 220, 50, ['not stamped', 'last trial\'s value: other'], 'grey', 12, bold_first=True)
    s.box(270, 100, 220, 50, ['the right value', 'other'], 'blue', 12, bold_first=True)
    s.text(500, 130, 'the same: the race is not seen', 12, INK, bold=True)
    return s.html()


def frame_a():
    """Steps 5 and 12: App A's frame, its four barriers, and which detector sees each one left out."""
    s = Svg(760, 490, 'l71-frame-a')
    x, w = 20, 380
    rows = [
        ('do', ['the scene: 32 x 32 groups', 'writes hdr'], 'blue'),
        ('bar', ['barrier "scene"', 'compute: storage write to storage read'], 'amber'),
        ('meter', ['the meter, level 0: 256 groups, one a tile', 'reads hdr, writes tiles',
                   'its tree: barrier "tree" at every round'], 'purple'),
        ('bar', ['barrier "tiles"', 'compute: storage write to storage read and write'], 'amber'),
        ('meter', ['the meter, level 1: one group', 'reads tiles, writes mean',
                   'its tree: barrier "tree" at every round'], 'purple'),
        ('bar', ['barrier "mean"', 'compute: storage write to storage read'], 'amber'),
        ('do', ['the exposure: 32 x 32 groups', 'reads hdr, tiles and mean, writes picture'], 'blue'),
        ('do', ['picture to TRANSFER_SRC, blit onto the target'], 'grey'),
    ]
    y = 14
    places = []
    for kind, lines, col in rows:
        h = 14 + 16 * len(lines)
        s.box(x, y, w, h, lines, col, 12, bold_first=True)
        places.append((kind, y, h))
        y += h + 12
    for (k1, y1, h1), (k2, y2, h2) in zip(places, places[1:]):
        s.arrow(x + w / 2, y1 + h1, x + w / 2, y2 - 1)
    tx = 430
    # The three barriers between dispatches: what --mistake shows when each is left out.
    for kind, yy, hh in places:
        if kind == 'bar':
            s.line(x + w + 4, yy + hh / 2, tx - 6, yy + hh / 2, dashed=True)
            s.text(tx, yy + hh / 2 - 3, 'left out: the layer reports a hazard', 12, INK, bold=True)
            s.text(tx, yy + hh / 2 + 13, 'the picture, on this GPU: unchanged', 12, SOFT)
    # The barrier inside the tree, the fourth: beside the exposure and the blit, where no barrier note stands.
    ey = places[6][1]
    s.box(tx, ey, 310, 66, ['barrier "tree", in the meter\'s shader', 'left out: the picture is wrong',
                            'the layer: says nothing'], 'red', 12, bold_first=True)
    return s.html()


def tree_race():
    """Step 5: one group of the meter without the barrier at the end of each round, as this GPU ran it (what fits)."""
    s = Svg(760, 330, 'l71-tree-race')
    s.text(20, 20, 'subgroup 0 (lanes 0 to 7) runs every round before subgroup 1 runs any: there is no barrier to wait at', 12,
           INK, bold=True)
    rows = [
        ('128', 'adds entries 128 to 135', 'as loaded: right', 'green'),
        ('64', 'adds entries 64 to 71', 'lanes 64 to 71 have not added 192 to 199 yet', 'red'),
        ('32', 'adds entries 32 to 39', 'lanes 32 to 39 have added nothing yet', 'red'),
        ('16', 'adds entries 16 to 23', 'lanes 16 to 23 have added nothing yet', 'red'),
        ('8', 'adds entries 8 to 15', 'lanes 8 to 15 have added nothing yet', 'red'),
        ('4, 2, 1', 'lanes 0 to 3, 1, 0 add', 'entries subgroup 0 wrote itself: right', 'green'),
    ]
    y = 38
    for stride, what, why, col in rows:
        s.box(20, y, 110, 34, [f'stride {stride}'], 'grey', 12, bold_first=True)
        s.box(140, y, 210, 34, [what], 'blue', 12)
        s.box(360, y, 380, 34, [why], col, 12)
        y += 42
    s.text(20, y + 16, 'lane 0 then writes part[0]: 6 entries for each of lanes 0 to 7, 48 of the 256 values', 12, INK, bold=True)
    s.text(20, y + 34, 'worked out this way, both levels, the picture comes out as App A drew it (Step 5)', 12, SOFT)
    return s.html()


def detector_b():
    """Steps 14 and 15: App B's detector, one group, as the shader runs it."""
    s = flow('l71-detector-b', [
        ('start', ['lane 0 sets the shared count to 0', 'then barrier(): every lane']),
        ('do', ['the subject publishes: cell[lane] = lane + trial', 'plus 1000 in the control, group 3'], 'blue'),
        ('do', ['barrier(): the subject\'s', '--mistake subject leaves it out'], 'amber'),
        ('do', ['the detector reads cell[(lane + 1) % 64]', 'not other + trial: wrong += 1, the lane\'s own'], 'blue'),
        ('do', ['barrier(): the detector\'s own', '--mistake detector leaves it out'], 'amber'),
        ('do', ['subgroupAdd(wrong); one lane a subgroup', 'atomicAdd of that sum to the shared count'], 'purple'),
        ('do', ['barrier(): before lane 0 reads the count', '--mistake total leaves it out'], 'amber'),
        ('end', ['each lane writes its count and subgroup; lane 0 the total']),
    ], main_w=440, side_w=240, size=12)
    # The loop: from the detector's own barrier back to the next trial's publish.
    s.path('M460,358 L540,358 L540,104 L462,104')
    s.text(552, 222, 'next trial', 12, INK, bold=True)
    s.text(552, 240, '(200 in all)', 12, INK)
    return s.html()


def levels():
    """Step 10: the meter's two levels, one shader, the push constant choosing what goes in and where the sum goes."""
    s = Svg(760, 300, 'l71-levels')
    s.text(20, 20, 'level 0: 256 groups, one a tile of 32 x 32 pixels', 12, INK, bold=True)
    for k in range(6):
        s.rect(20 + k * 38, 32, 30, 30, 'blue', 3)
    s.text(254, 52, '... 256 tiles', 12, SOFT)
    s.box(20, 76, 330, 66, ['one group: 256 invocations, 2 x 2 pixels each',
                            'log luminance into part[lane]; barrier()',
                            'rounds 128, 64, ... 1, a barrier() each'], 'purple', 12, bold_first=True)
    s.arrow(185, 142, 185, 170)
    s.box(20, 172, 330, 34, ['lane 0: tiles[group] = part[0]'], 'green', 12)
    s.text(410, 20, 'level 1: one group, after the barrier "tiles"', 12, INK, bold=True)
    s.box(410, 32, 330, 46, ['the 256 tiles\' sums, one a lane', 'tiles[lane] into part[lane]; barrier()'], 'blue', 12, bold_first=True)
    s.box(410, 96, 330, 46, ['the same tree: rounds 128 ... 1', 'a barrier() each'], 'purple', 12, bold_first=True)
    s.arrow(575, 78, 575, 94)
    s.arrow(575, 142, 575, 170)
    s.box(410, 172, 330, 34, ['lane 0: mean = part[0] / (512 x 512)'], 'green', 12)
    s.path('M350,189 L380,189 L380,55 L408,55')
    s.text(20, 236, 'one shader, meter.comp, for both: the push constant "level" chooses where the values come from', 12, INK)
    s.text(20, 254, '(the picture, or the tiles) and where the sum goes (the group\'s tile, or the mean)', 12, INK)
    s.text(20, 280, 'a group\'s barrier() holds one group only: the second level is a second dispatch, after a barrier', 12, SOFT)
    return s.html()


def ring():
    """Step 18: from a pixel of a ring's square to its band, its lane and its colour."""
    s = Svg(760, 300, 'l71-ring')
    import math
    cx, cy = 150, 150
    for lane in range(64):
        a0, a1 = lane / 64 * 2 * math.pi, (lane + 1) / 64 * 2 * math.pi
        pts = []
        for a, r in ((a0 + 0.01, 64 * 0.9), (a0 + 0.01, 110 * 0.9), (a1 - 0.01, 110 * 0.9), (a1 - 0.01, 64 * 0.9)):
            pts.append(f'{cx + r * math.sin(a):.1f},{cy - r * math.cos(a):.1f}')
        fill = '#FED7D7' if lane == 7 else '#C6F6D5'
        s.parts.append(f'<polygon points="{" ".join(pts)}" fill="{fill}" stroke="#2F855A" stroke-width="0.6"/>')
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{56 * 0.9:.1f}" fill="none" stroke="#718096" stroke-width="{8 * 0.9:.1f}"/>')
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{44 * 0.9:.1f}" fill="#C6F6D5" stroke="#2F855A" stroke-width="1"/>')
    a = 7.5 / 64 * 2 * math.pi
    px, py = cx + 87 * 0.9 * math.sin(a), cy - 87 * 0.9 * math.cos(a)
    s.line(cx, cy, px, py)
    s.line(cx, cy, cx, cy - 115)
    s.text(cx + 4, 24, 'lane 0, straight up', 11, SOFT)
    s.text(px + 6, py - 4, 'lane 7', 11, INK, bold=True)
    tx = 320
    rows = [
        ('the square', 'group = (y / 256) x 2 + x / 256'),
        ('from the centre', 'd = the pixel + 0.5 - (128, 128); r = |d|'),
        ('the turn', 'fract(atan(d.x, -d.y) / 2 pi + 1): 0 up, clockwise'),
        ('the lane', 'turn x 64, at most 63'),
        ('64 <= r < 110', 'a lantern: green, or red by its wrong reads'),
        ('52 <= r < 60', 'the band: grey by gl_SubgroupID'),
        ('r < 44', 'the middle: the group\'s count'),
    ]
    for k, (a_, b_) in enumerate(rows):
        y = 30 + k * 38
        s.box(tx, y, 120, 30, [a_], 'grey', 11, bold_first=True)
        s.box(tx + 128, y, 300, 30, [b_], 'blue', 11)
    return s.html()
