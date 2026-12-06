"""Lesson 117's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
OUT116 = Path(__file__).resolve().parents[1].joinpath('116', 'renders', 'make.out').read_text().splitlines()


def route():
    s = Svg(760, 92, 'l117-route')
    boxes = [(132, ['Steps 1 to 6', 'measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (218, ['Steps 8 to 13', 'App A: a sunflower'], 'blue'), (218, ['Steps 14 to 18', 'App B: a city'], 'green'),
             (66, ['Step 19', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def grow():
    """Steps 5 and 12: the head's seeds frame by frame, and what each frame does to the bottom level."""
    s = Svg(760, 250, 'l117-grow')
    s.text(20, 18, 'App A, frame by frame: the seeds (bars), and what the frame does to the bottom level', 12, INK, bold=True)
    base, top = 170, 40
    for f in range(16):
        seeds = 80 * min(f // 2 + 1, 8)
        x = 40 + f * 44
        h = (base - top) * seeds / 640
        s.rect(x, base - h, 28, h, 'grey', 2)
        grew = f % 2 == 0
        s.box(x - 4, 180, 36, 22, ['R' if grew else 'U'], 'amber' if grew else 'blue', 11, bold_first=True)
        s.text(x + 14, 220, str(f), 10, SOFT, anchor='middle')
    s.text(20, 220, 'f', 10, SOFT)
    s.text(40, 36, '640 seeds, 20,480 triangles: the most the structure is made for', 10, SOFT)
    s.text(20, 242, 'R: more seeds than at the last build, so a rebuild (mode BUILD). U: the same seeds, swirled: a refit (mode UPDATE).', 11, INK)
    return s.html()


def timer():
    """Step 13: one frame's command buffer with the timer's regions, and the next frame reading them."""
    s = Svg(760, 230, 'l117-timer')
    s.text(20, 18, "frame N's command buffer, in order, and where frame N + 1 reads its two regions", 12, INK, bold=True)
    items = [(60, ['Reset'], 'grey'), (70, ['Begin 0'], 'purple'), (70, ['Begin 1'], 'purple'),
             (130, ['rebuild or refit', 'the bottom level'], 'amber'), (60, ['End 1'], 'purple'),
             (150, ['top level, trace,', 'blit'], 'grey'), (60, ['End 0'], 'purple')]
    x = 20
    for w, text, col in items:
        s.box(x, 40, w, 46, text, col, 11, bold_first=True)
        x += w + 8
    s.line(176, 98, 438, 98, col='#6B46C1')
    s.text(307, 114, 'region 1: the work timed', 10, SOFT, anchor='middle')
    s.line(98, 126, 742, 126, col='#6B46C1')
    s.text(420, 142, 'region 0: the whole frame', 10, SOFT, anchor='middle')
    s.box(20, 160, 230, 46, ['Submit; the framework waits', "for frame N's fence"], 'grey', 11, bold_first=True)
    s.box(290, 160, 250, 46, ['frame N + 1 begins: Read()', 'before its own Reset'], 'green', 11, bold_first=True)
    s.arrow(252, 183, 288, 183)
    s.text(20, 224, "A time exists once its work has run: frame N's bar is drawn by frame N + 1, and the last frame's never.", 11, INK)
    return s.html()


def split():
    """Steps 5, 16 and 17: the city built once, the drones in a ring of two slots, and what each frame binds."""
    s = Svg(760, 250, 'l117-split')
    s.text(20, 18, 'App B: two top levels, one built once, one rebuilt each frame into a ring of two slots', 12, INK, bold=True)
    s.box(20, 40, 210, 56, ['the city: 256 records', 'built once, in Setup'], 'grey', 11, bold_first=True)
    s.box(20, 120, 210, 46, ['slot 0: 6 drones', 'built by frames 0, 2, 4 ...'], 'blue', 11, bold_first=True)
    s.box(20, 180, 210, 46, ['slot 1: 6 drones', 'built by frames 1, 3, 5 ...'], 'green', 11, bold_first=True)
    s.box(320, 60, 200, 46, ['frame 11: SlotFor(11) = 1', 'writes and builds slot 1'], 'green', 11, bold_first=True)
    s.box(560, 40, 180, 40, ['binding 1: the city'], 'grey', 11)
    s.box(560, 96, 180, 40, ['binding 2: slot 1, now'], 'green', 11)
    s.box(560, 152, 180, 40, ['binding 3: slot 0, the trail'], 'blue', 11)
    s.arrow(232, 68, 558, 60)
    s.arrow(522, 92, 558, 114)
    s.arrow(232, 145, 558, 170)
    s.text(320, 140, "slot 0 still holds frame 10's drones", 10, SOFT)
    s.text(20, 244, 'Each frame builds 6 records, not 262: what never moves is never built again.', 11, INK)
    return s.html()


def reach():
    """Step 15: the three queries along one ray, each reaching only as far as the nearest hit so far."""
    s = Svg(760, 200, 'l117-reach')
    s.text(20, 18, 'one ray, three queries: each looks only nearer than what the ones before found', 12, INK, bold=True)
    s.text(20, 52, '1. the city', 11, INK, bold=True)
    s.line(160, 48, 700, 48)
    s.rect(560, 38, 14, 20, 'grey', 2)
    s.text(567, 74, 'a tower: nearest', 10, SOFT, anchor='middle')
    s.text(20, 112, "2. this frame's drones", 11, INK, bold=True)
    s.line(160, 108, 560, 108, col='#2B6CB0')
    s.parts.append('<circle cx="640" cy="108" r="10" fill="#BEE3F8" stroke="#2B6CB0" stroke-width="1.5"/>')
    s.text(640, 134, 'behind it: never found', 10, SOFT, anchor='middle')
    s.text(20, 162, "3. the last frame's drones", 11, INK, bold=True)
    s.line(160, 158, 560, 158, col='#2F855A')
    s.parts.append('<circle cx="420" cy="158" r="10" fill="#C6F6D5" stroke="#2F855A" stroke-width="1.5"/>')
    s.text(420, 184, 'nearer: mixed in, 0.45', 10, SOFT, anchor='middle')
    s.text(160, 92, 'from the eye, 0 ...', 10, SOFT)
    s.text(470, 92, '... to the tower', 10, SOFT)
    return s.html()


def loop():
    """Steps 1 and 2: a ray down through three non-opaque panels, each a candidate the proceed loop hands the shader."""
    s = Svg(760, 250, 'l117-loop')
    s.text(20, 18, 'from the side: a ray straight down through the three panels, at z 0.6, 0.3 and 0', 12, INK, bold=True)
    for k, (z, x0) in enumerate([(0.6, -0.3), (0.3, 0.0), (0.0, 0.3)]):
        y = 200 - z * 220
        s.parts.append(f'<line x1="{230 + (x0 - 0.5) * 140:.0f}" y1="{y:.0f}" x2="{230 + (x0 + 0.5) * 140:.0f}" y2="{y:.0f}" stroke="#3366E6" stroke-width="4"/>')
        s.text(12, y + 4, f'z {z}', 10, SOFT)
    s.arrow(230, 40, 230, 214)
    s.text(236, 52, 'the ray, x 0', 10, SOFT)
    for k, y in enumerate([200 - 0.6 * 220, 200 - 0.3 * 220, 200]):
        s.parts.append(f'<circle cx="230" cy="{y:.0f}" r="5" fill="#C05621"/>')
    steps = [('rayQueryProceedEXT: true', 'a candidate: count 1'), ('rayQueryProceedEXT: true', 'a candidate: count 2'),
             ('rayQueryProceedEXT: true', 'a candidate: count 3'), ('rayQueryProceedEXT: false', 'nothing left: the loop ends')]
    s.text(400, 44, 'the four calls, in order (not by height)', 11, INK, bold=True)
    for k, (a, b) in enumerate(steps):
        y = 70 + k * 38
        s.text(400, y, a, 11, INK, bold=True)
        s.text(400, y + 16, b, 11, SOFT)
    s.text(20, 240, 'Not opaque, each panel is handed to the shader to accept or ignore; the order they come in is the traversal\'s.', 11, INK)
    return s.html()


def work():
    """Steps 4 and 5: the trace's candidates in one frame against the triangles each build reads."""
    s = Svg(760, 230, 'l117-work')
    total = int(next(l for l in OUT if 'candidates in all' in l).split('all: ')[1].split(',')[0])
    grid = int(next(l for l in OUT116 if 'triangles: built' in l).split()[0])
    s.text(20, 18, 'triangle work in one frame: the candidates this frame\'s rays were handed, against what each build reads', 12, INK, bold=True)
    rows = [(f'this frame\'s trace, 4,096 rays', total, 'amber', 'candidates, measured'),
            ('a build of the panel', 2, 'blue', 'triangles, at least once each'),
            ('a build of Lesson 116\'s grid', grid, 'blue', 'triangles, at least once each')]
    top = max(r[1] for r in rows)
    for k, (title, v, col, unit) in enumerate(rows):
        y = 44 + k * 44
        s.text(20, y + 14, title, 11, INK, bold=True)
        s.rect(230, y, max(2, 360 * v / top), 20, col, 2)
        s.text(600, y + 14, f'{v:,}', 11, INK, bold=True)
        s.text(600, y + 30, unit, 10, SOFT)
    s.text(20, 196, 'The trace grows with the rays and the surfaces each crosses; a build with the triangles of all it rebuilds.', 11, INK)
    s.text(20, 214, 'Rebuild Lesson 116\'s grid each frame, and its build alone reads more triangles than this whole frame\'s rays were handed.', 11, INK)
    return s.html()
