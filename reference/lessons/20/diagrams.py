"""Lesson 20's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 92, 'l20-route')
    s.box(10, 22, 196, 50, ['Steps 1 to 7', 'SPIR-V, machine code, counts'], 'purple', 11, bold_first=True)
    s.arrow(207, 47, 221, 47)
    s.box(222, 22, 196, 50, ['Steps 8 and 9', 'the chain, in numbers'], 'blue', 11, bold_first=True)
    s.arrow(419, 47, 433, 47)
    s.box(434, 22, 196, 50, ['Step 10', 'your shader, twice, no lines'], 'blue', 11, bold_first=True)
    s.arrow(631, 47, 645, 47)
    s.box(646, 22, 104, 50, ['Step 11', '8 and 2 checks'], 'green', 11, bold_first=True)
    return s.html()


def checks():
    """The picture the checks draw, to scale (1.2 screen units a pixel), and the six pixels they read."""
    s = Svg(760, 300, 'l20-checks')
    k, ox, oy = 1.2, 20, 40
    X = lambda x: ox + x * k
    Y = lambda y: oy + y * k
    s.text(20, 22, 'the checks\' picture, 320 by 200, and the six pixels they read', 13, '#2D3748', bold=True)
    s.parts.append('<defs><linearGradient id="l20-warm" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#000000"/>'
                   '<stop offset="1" stop-color="#FF4D1A"/></linearGradient><linearGradient id="l20-cool" x1="0" y1="0" '
                   'x2="0" y2="1"><stop offset="0" stop-color="#1A66FF"/><stop offset="1" stop-color="#000000"/>'
                   '</linearGradient></defs>')
    s.parts.append(f'<rect x="{X(0)}" y="{Y(0)}" width="{160 * k}" height="{200 * k}" fill="url(#l20-warm)"/>')
    s.parts.append(f'<rect x="{X(160)}" y="{Y(0)}" width="{160 * k}" height="{200 * k}" fill="url(#l20-cool)"/>')
    s.line(X(160), Y(0) - 6, X(160), Y(200) + 6, dashed=True, col='#2D3748')
    pts = [('A', 80, 50, 8, 4), ('B', 80, 150, 8, 4), ('C', 240, 50, 8, 4), ('D', 240, 150, 8, 4), ('E', 159, 100, -16, 4),
           ('F', 160, 100, 7, 4)]
    for name, x, y, dx, dy in pts:
        px, py = X(x + 0.5), Y(y + 0.5)
        s.parts.append(f'<circle cx="{px:.2f}" cy="{py:.2f}" r="3.5" fill="#FFFFFF" stroke="#1A202C" stroke-width="1.2"/>')
        s.parts.append(f'<text x="{px + dx:.1f}" y="{py + dy:.1f}" font-size="12" font-weight="600" fill="#FFFFFF">{name}</text>')
    L = 426
    rows = [('The left half: (1.0, 0.3, 0.1) times uv.y', '#2D3748', True),
            ('A  (80, 50), a quarter down: rgb(64, 19, 6)', '#2D3748', False),
            ('B  (80, 150), three quarters: rgb(192, 58, 19)', '#2D3748', False),
            ('The right half: (0.1, 0.4, 1.0) times 1 - uv.y', '#2D3748', True),
            ('C  (240, 50): rgb(19, 76, 191)', '#2D3748', False),
            ('D  (240, 150): rgb(6, 25, 63)', '#2D3748', False),
            ('Beside the split (dashed), at uv.x = 0.5:', '#2D3748', True),
            ('E  (159, 100), last on the left: rgb(128, 38, 13)', '#2D3748', False),
            ('F  (160, 100), first on the right: rgb(13, 51, 127)', '#2D3748', False),
            ('All within 3 levels. Two checks read the SPIR-V:', '#4A5568', False),
            ('no OpBranchConditional, no OpSelectionMerge.', '#4A5568', False)]
    for i, (txt, col, bold) in enumerate(rows):
        s.text(L, 52 + i * 21 + (6 if i >= 3 else 0) + (6 if i >= 6 else 0) + (6 if i >= 9 else 0), txt, 12, col, bold=bold)
    return s.html()


def chain():
    """Two translations, and the tool that shows each."""
    s = Svg(760, 190, 'l20-chain')
    s.text(20, 20, 'one shader, two translations, and how to see each', 13, '#2D3748', bold=True)
    s.box(20, 40, 150, 56, ['GLSL', 'what you write'], 'grey', 11, bold_first=True)
    s.arrow(171, 68, 238, 68)
    s.box(240, 40, 180, 56, ['SPIR-V', 'the same for every GPU'], 'blue', 11, bold_first=True)
    s.arrow(421, 68, 548, 68)
    s.box(550, 40, 190, 56, ['machine code', 'one GPU\'s own instructions'], 'purple', 11, bold_first=True)
    s.text(180, 60, 'glslang', 11, '#2D3748')
    s.text(432, 56, 'the driver, at', 11, '#2D3748')
    s.text(432, 86, 'pipeline creation', 11, '#2D3748')
    s.box(240, 120, 180, 46, ['spirv-dis', 'prints SPIR-V as text'], 'green', 11, bold_first=True)
    s.box(550, 120, 190, 46, ['a driver\'s own tool', 'here: GALLIVM_DEBUG=asm'], 'green', 11, bold_first=True)
    s.arrow(330, 97, 330, 118)
    s.arrow(645, 97, 645, 118)
    s.text(20, 140, 'Reading the first', 12, '#2D3748')
    s.text(20, 158, 'shows what you asked', 12, '#2D3748')
    s.text(20, 176, 'for; the second, what runs.', 12, '#2D3748')
    return s.html()


def ifblocks():
    """branch.frag's if (Step 2's listing) as SPIR-V's blocks."""
    s = Svg(760, 290, 'l20-ifblocks')
    s.text(20, 20, 'branch.frag\'s if in SPIR-V: four blocks, each starting with OpLabel', 13, '#2D3748', bold=True)
    s.box(180, 34, 400, 76, ['%5: the start', '%32 = OpFOrdLessThan ... (uv.x < 0.5)', 'OpSelectionMerge %34',
                             'OpBranchConditional %32 %33 %46'], 'blue', 11, bold_first=True)
    s.box(40, 132, 300, 54, ['%33: the left side', 'colour = vec3(1.0, 0.3, 0.1) * uv.y'], 'amber', 11, bold_first=True)
    s.box(420, 132, 300, 54, ['%46: the right side', 'colour = vec3(0.1, 0.4, 1.0) * (1.0 - uv.y)'], 'purple', 11, bold_first=True)
    s.box(200, 216, 360, 54, ['%34: the merge', 'both sides arrive here; out_color is written'], 'green', 11, bold_first=True)
    s.arrow(300, 111, 200, 130)
    s.arrow(460, 111, 560, 130)
    s.arrow(190, 187, 300, 214)
    s.text(200, 120, 'true', 11, '#2D3748')
    s.text(530, 120, 'false', 11, '#2D3748')
    s.arrow(570, 187, 460, 214)
    s.text(20, 286, 'OpSelectionMerge, before the branch, names the block where it rejoins: shader SPIR-V requires it.', 11, '#4A5568')
    return s.html()


def lanes():
    """How an if becomes a mask on 8 lanes (a made-up subgroup, laid out as Lesson 19 measured)."""
    s = Svg(760, 272, 'l20-lanes')
    s.text(20, 20, 'a made-up subgroup that straddles the split: 8 lanes, one instruction for all of them, and a mask', 13, '#2D3748', bold=True)
    xs = ['0.48', '0.49', '0.48', '0.49', '0.50', '0.51', '0.50', '0.51']
    for i, x in enumerate(xs):
        left = float(x) < 0.5
        s.box(20 + i * 90, 40, 82, 40, [f'lane {i}', f'uv.x {x}'], 'grey', 11, bold_first=True)
        s.box(20 + i * 90, 106, 82, 34, ['1' if left else '0'], 'amber' if left else 'blue', 11)
        s.box(20 + i * 90, 174, 82, 40, ['left side' if left else 'right side'], 'amber' if left else 'grey', 11)
    s.text(20, 98, 'vcmpltps ... %k1: uv.x < 0.5 for 8 lanes at once, one bit per lane in the mask register k1', 11, '#2D3748')
    s.text(20, 166, 'the right side is worked out in all 8 lanes; the left side\'s three results, {%k1}, are written over it', 11, '#2D3748')
    s.text(20, 240, 'Lanes 0 to 3 are the left two columns of a 4 by 2 block, as Lesson 19 measured. In this lesson\'s picture', 11, '#4A5568')
    s.text(20, 258, 'no subgroup straddles the split (Step 4); with masks, a subgroup costs the same either way.', 11, '#4A5568')
    return s.html()
