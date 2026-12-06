"""Lesson 45's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, GREEN, BLUE = '#2D3748', '#718096', '#C53030', '#2F855A', '#2B6CB0'
SAMPLES4 = [(0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875)]   # Lesson 25's table, sample 0 first


def route():
    s = Svg(760, 92, 'l45-route')
    s.box(10, 22, 170, 50, ['Steps 1 to 8', 'measured; the files'], 'purple', 11, bold_first=True)
    s.arrow(181, 47, 193, 47)
    s.box(194, 22, 130, 50, ['Steps 9, 10', 'two features'], 'blue', 11, bold_first=True)
    s.arrow(325, 47, 337, 47)
    s.box(338, 22, 140, 50, ['Steps 11 to 13', 'what it can draw'], 'blue', 11, bold_first=True)
    s.arrow(479, 47, 491, 47)
    s.box(492, 22, 140, 50, ['Steps 14, 15', 'the resolve'], 'blue', 11, bold_first=True)
    s.arrow(633, 47, 645, 47)
    s.box(646, 22, 104, 50, ['Step 16', 'the tests'], 'green', 11, bold_first=True)
    return s.html()


def _pixel(s, ox, oy, size, covered, edge=True, labels=True):
    s.parts.append(f'<rect x="{ox}" y="{oy}" width="{size}" height="{size}" fill="#FFFFFF" stroke="{INK}" stroke-width="1.5"/>')
    if edge:   # the edge x + y = 1: the triangle is above and left of it
        s.parts.append(f'<polygon points="{ox},{oy} {ox + size},{oy} {ox},{oy + size}" fill="#BEE3F8" fill-opacity="0.6"/>')
        s.parts.append(f'<line x1="{ox + size}" y1="{oy}" x2="{ox}" y2="{oy + size}" stroke="{BLUE}" stroke-width="2"/>')
    for k, (x, y) in enumerate(SAMPLES4):
        cx, cy = ox + x * size, oy + y * size
        fill = INK if k in covered else '#FFFFFF'
        s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="6" fill="{fill}" stroke="{INK}" stroke-width="1.5"/>')
        if labels: s.text(cx + 9, cy + 4, str(k), 11, INK)


def pixel():
    """Step 1: one pixel on an edge, its four samples, and the resolve."""
    s = Svg(760, 280, 'l45-pixel')
    s.text(20, 22, 'one pixel the triangle\'s edge crosses, at 4 samples: the triangle covers samples 0 and 2', 13, INK, bold=True)
    _pixel(s, 30, 50, 150, {0, 2})
    s.text(30, 226, 'filled: covered (x + y < 1)', 11, SOFT)
    s.box(230, 50, 230, 64, ['the fragment shader runs once', 'its colour, white, is written to', 'samples 0 and 2 only'], 'blue', 11, bold_first=True)
    s.box(230, 136, 230, 64, ['samples 1 and 3 keep', 'the clear colour, black'], 'grey', 11, bold_first=True)
    s.box(510, 92, 230, 64, ['the resolve: their average', '(255 + 0 + 255 + 0) / 4 = 127.5: 128'], 'green', 11, bold_first=True)
    s.arrow(461, 82, 508, 112)
    s.arrow(461, 168, 508, 138)
    s.text(20, 254, 'With one sample, at the centre (0.5, 0.5), exactly on this right edge, the top-left rule leaves it uncovered: black.', 12, INK)
    s.text(20, 272, 'Pixel (14, 5) of Step 1 is this pixel: . at one sample, 2 at four. Four samples give 0, 64, 128, 191 or 255.', 12, INK)
    return s.html()


def shading():
    """Step 3: one run a pixel, or one run a sample."""
    s = Svg(760, 250, 'l45-shading')
    s.text(20, 22, 'the same pixel, samples 0 and 2 covered: who runs, and what gl_SampleMaskIn holds', 13, INK, bold=True)
    s.text(20, 52, 'without sample shading', 12, INK, bold=True)
    _pixel(s, 20, 64, 110, {0, 2})
    s.box(150, 70, 200, 98, ['one run for the pixel', 'gl_SampleMaskIn: bits 0 and 2', 'at the pixel\'s centre', 'its colour to both samples'], 'blue', 11, bold_first=True)
    s.text(400, 52, 'with sample shading, or gl_SampleID read', 12, INK, bold=True)
    _pixel(s, 400, 64, 110, {0, 2})
    s.box(530, 70, 210, 98, ['one run for each sample', 'run 1: sample 0, mask bit 0', 'run 2: sample 2, mask bit 2', 'each at its own sample\'s place'], 'green', 11, bold_first=True)
    s.text(20, 206, 'Each covered sample gets a run of its own: measured inside the triangle, one bit of gl_SampleMaskIn a run. Colour', 12, INK)
    s.text(20, 224, 'that changes inside a pixel (a fine pattern, a sharp highlight) is then worked out at each sample, not once.', 12, INK)
    return s.html()


def support():
    """Step 4: the limits, a floor for a kind of format; one format's own counts; the choice."""
    s = Svg(760, 268, 'l45-support')
    s.text(20, 22, 'two answers to "how many samples?", and how ChooseSampleCount uses one of them', 13, INK, bold=True)
    s.box(20, 44, 350, 84, ['the limits, for every format of a kind', 'framebufferColorSampleCounts: 1 4', 'framebufferIntegerColorSampleCounts: 1',
                            'framebufferDepthSampleCounts: 1 4'], 'grey', 11, bold_first=True)
    s.box(390, 44, 350, 84, ['one format, one usage', 'R8G8B8A8_UNORM, colour attachment: 1 4', 'R32_UINT, colour attachment: 1 4',
                             'D32_SFLOAT, depth attachment: 1 4'], 'blue', 11, bold_first=True)
    s.text(20, 148, 'The specification makes each format\'s counts a superset of its kind\'s limit: R32_UINT may have 4 here though the', 12, INK)
    s.text(20, 166, 'integer limit is 1. The limit is what every integer format can have; the query is the truth for this one.', 12, INK)
    s.box(20, 186, 220, 56, ['each attachment\'s counts', 'ImageSampleCounts'], 'blue', 11, bold_first=True)
    s.box(270, 186, 200, 56, ['ANDed together', 'what all of them can have'], 'grey', 11, bold_first=True)
    s.box(500, 186, 240, 56, ['HighestSampleCount', 'the largest, at most the wanted'], 'green', 11, bold_first=True)
    s.arrow(241, 214, 268, 214)
    s.arrow(471, 214, 498, 214)
    return s.html()


def resolve():
    """Step 5: which resolve mode a kind of attachment takes."""
    s = Svg(760, 252, 'l45-resolve')
    s.text(20, 22, 'what an attachment of several samples is resolved with', 13, INK, bold=True)
    rows = [('a float or normalized colour', 'AVERAGE', 'the mean of the samples: soft edges', 'blue'),
            ('an integer colour (_UINT, _SINT)', 'SAMPLE_ZERO', 'sample 0: a mean of ids is no id', 'amber'),
            ('depth', 'in supportedDepthResolveModes', 'SAMPLE_ZERO everywhere; here, only it', 'grey'),
            ('stencil', 'in supportedStencilResolveModes', 'likewise', 'grey')]
    for k, (kind, mode, why, col) in enumerate(rows):
        y = 40 + k * 46
        s.box(20, y, 220, 38, [kind], col, 11)
        s.box(250, y, 230, 38, [mode], col, 11, bold_first=True)
        s.text(492, y + 23, why, 11, INK)
    s.text(20, 242, 'And always: the attachment has several samples, the image it goes into has one, and the two share a format.', 12, INK)
    return s.html()


def choose_flow():
    """Step 13: ChooseSampleCount."""
    return flow('l45-choose', [
        ('start', ['ChooseSampleCount(physical, attachments, wanted)']),
        ('if', ['no attachments at all?'], ['InvalidArgument'], 'red', 'exit'),
        ('do', ['for each format: has it depth or stencil?', 'then depth-stencil usage, otherwise colour usage']),
        ('if', ['the format\'s counts with that usage: refused?', 'ImageSampleCounts failed'], ['return its error'], 'red', 'exit'),
        ('do', ['keep its counts; then back to the top for the next format,', 'and after the last one:']),
        ('end', ['the counts every attachment allows,', 'and the highest of them not above the one wanted']),
    ], main_w=440, side_w=250, size=13).html()


def problems_flow():
    """Step 14: ResolveProblems, the rules in order."""
    return flow('l45-problems', [
        ('start', ['ResolveProblems(desc, limits)']),
        ('if', ['is the mode NONE?', 'nothing is resolved'], ['no problems'], 'green', 'exit'),
        ('do', ['1 sample? (06861)', 'resolve target not 1 sample? (06864)', 'formats differ? (06865)']),
        ('do', ['colour: integer and not SAMPLE_ZERO (06130),', 'or not integer and not AVERAGE (06129)']),
        ('do', ['a format with depth: mode not in depthResolveModes (06102)', 'with stencil: mode not in stencilResolveModes (06103)']),
        ('end', ['every broken rule, in this order']),
    ], main_w=450, side_w=200, size=13).html()
