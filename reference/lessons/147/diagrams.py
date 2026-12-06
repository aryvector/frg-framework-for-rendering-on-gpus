"""Lesson 147's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l147-route')
    boxes = [(132, ['Steps 1 to 6', 'measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (230, ['Steps 8 to 13', 'App A: where was it?'], 'blue'),
             (210, ['Steps 14 to 18', 'App B: ghosts'], 'green'), (66, ['Step 19', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def passes():
    """Steps 1 and 7: two passes, one image between them, and the barrier."""
    s = Svg(760, 230, 'l147-passes')
    s.box(10, 30, 200, 70, ['pass 0, push {0, 1}', 'frame 0, from x -0.3', 'colour and depth'], 'blue', 12, bold_first=True)
    s.box(280, 30, 200, 70, ['the history', '128 x 128, R32G32_SFLOAT', 'at binding 2'], 'amber', 12, bold_first=True)
    s.box(550, 30, 200, 70, ['pass 1, push {1, 1}', 'frame 1, from x 0.3', 'classes and errors'], 'green', 12, bold_first=True)
    s.arrow(210, 65, 278, 65)
    s.text(244, 56, 'writes', 11, SOFT, 'middle')
    s.arrow(480, 65, 548, 65)
    s.text(514, 56, 'reads', 11, SOFT, 'middle')
    s.box(200, 118, 360, 44, ['the barrier, between the two dispatches', 'compute storage writes before compute storage reads'], 'red', 11, bold_first=True)
    s.text(10, 192, 'Pass 1 reads the history at other pixels than its own: Vulkan promises it sees pass 0\'s writes only after the', 12, INK)
    s.text(10, 212, 'barrier. Without pass 0, the history holds no depths, and nothing is valid.', 12, INK)
    return s.html()


def tests():
    """Steps 2 and 9: the tests, in order, for one pixel of frame 1."""
    s = Svg(760, 330, 'l147-tests')
    s.box(10, 20, 220, 56, ['frame 1\'s camera ray', 'its first hit: the surface p'], 'grey', 12, bold_first=True)
    s.arrow(230, 48, 268, 48)
    s.text(249, 40, 'hit', 11, SOFT, 'middle')
    s.box(270, 20, 220, 56, ['where frame 0 saw p', 'rounded to the nearest pixel'], 'blue', 12, bold_first=True)
    s.arrow(490, 48, 528, 48)
    s.box(530, 20, 220, 56, ['outside 0 to 127?', 'yes: off-screen, white'], 'grey', 12, bold_first=True)
    s.arrow(120, 76, 120, 112)
    s.box(10, 114, 220, 40, ['nothing hit: white too'], 'grey', 11)
    s.arrow(640, 76, 640, 112)
    s.text(650, 98, 'no', 11, SOFT)
    s.box(530, 114, 220, 56, ['the history there', 'frame 0\'s distance, or -1'], 'amber', 12, bold_first=True)
    s.arrow(530, 142, 492, 142)
    s.box(270, 114, 220, 56, ['-1, or more than 1% from', '|p - frame 0\'s eye|?'], 'amber', 12, bold_first=True)
    s.arrow(430, 170, 470, 196)
    s.text(462, 182, 'yes', 11, SOFT)
    s.box(400, 198, 220, 40, ['disoccluded, black'], 'red', 11)
    s.arrow(330, 170, 290, 196)
    s.text(276, 182, 'no', 11, SOFT)
    s.box(140, 198, 220, 40, ['within 1%: valid, grey'], 'green', 11)
    s.text(10, 274, 'Disoccluded means frame 0 saw something else at that pixel, nearer: the box; or nothing at all. Its colour', 12, INK)
    s.text(10, 294, 'there is not this surface\'s, and using it would paste the box onto the floor: a ghost.', 12, INK)
    return s.html()


def tests_a():
    """Steps 12 and 13: App A's tests, in order, for one pixel."""
    s = Svg(760, 330, 'l147-tests-a')
    s.box(10, 20, 220, 56, ['this pixel\'s motion vector', 'read from the motion target'], 'grey', 12, bold_first=True)
    s.arrow(230, 48, 268, 48)
    s.box(270, 20, 220, 56, ['last frame\'s pixel', 'centre + motion, rounded down'], 'blue', 12, bold_first=True)
    s.arrow(490, 48, 528, 48)
    s.box(530, 20, 220, 56, ['outside the targets?', 'yes: off-screen, amber'], 'grey', 12, bold_first=True)
    s.arrow(120, 76, 120, 112)
    s.box(10, 114, 220, 40, ['no last frame: amber too'], 'grey', 11)
    s.arrow(640, 76, 640, 112)
    s.text(650, 98, 'no', 11, SOFT)
    s.box(530, 114, 220, 56, ['last frame\'s depth there', 'read only now'], 'amber', 12, bold_first=True)
    s.arrow(530, 142, 492, 142)
    s.box(270, 114, 220, 56, ['more than 1% from p\'s depth', 'in last frame\'s view?'], 'amber', 12, bold_first=True)
    s.arrow(430, 170, 470, 196)
    s.text(462, 182, 'yes', 11, SOFT)
    s.box(400, 198, 220, 40, ['disoccluded, magenta: none'], 'red', 11)
    s.arrow(330, 170, 290, 196)
    s.text(276, 182, 'no', 11, SOFT)
    s.box(140, 198, 220, 40, ['valid, dark green: the history'], 'green', 11)
    s.text(10, 274, 'Step 12 writes the top row: every pixel on screen is valid for now. Step 13 adds the depth test, the', 12, INK)
    s.text(10, 294, 'second row. Both depths are along last frame\'s view: the one it stored, and p\'s, kept in the motion target.', 12, INK)
    return s.html()


def rounding():
    """Steps 4 and 8: the projected position, rounded and truncated."""
    s = Svg(760, 210, 'l147-rounding')
    for k in range(5):
        x = 80 + k * 140
        s.line(x, 60, x, 120, col=SOFT, dashed=True)
        s.text(x, 140, f'pixel {k} centre', 11, SOFT, 'middle')
    s.line(40, 90, 720, 90, col=INK)
    xp = 80 + 2.7 * 140
    s.rect(xp - 5, 85, 10, 10, 'red', 5)
    s.text(xp, 50, 'the surface was at 2.7', 11, RED, 'middle')
    s.text(10, 170, 'Pixel centres are whole numbers. floor(2.7 + 0.5) is 3, the nearest; int(2.7) is 2, one pixel short of it.', 12, INK)
    s.text(10, 190, 'Truncated, 7,826 pixels fetched a neighbour; 2,206 of those were more than 1% off in distance: the speckles.', 12, INK)
    return s.html()


def frame_a():
    """Steps 5 and 9: App A's frame: two passes, this frame's pair of targets, last frame's pair, the poster."""
    s = Svg(760, 330, 'l147-frame-a')
    s.box(10, 20, 190, 64, ['pass 1, scene.comp', 'one invocation a pixel', 'of the targets'], 'blue', 12, bold_first=True)
    s.box(270, 10, 220, 40, ['this frame\'s pair k: colour, depth'], 'amber', 11)
    s.box(270, 58, 220, 40, ['motion: x, y, last frame\'s depth'], 'amber', 11)
    s.arrow(200, 40, 268, 30)
    s.arrow(200, 64, 268, 78)
    s.text(234, 26, 'writes', 11, SOFT, 'middle')
    s.box(270, 110, 220, 40, ['last frame\'s pair 1 - k'], 'purple', 11)
    s.box(560, 20, 190, 64, ['pass 2, reproject.comp', 'classes each pixel', 'and draws the poster'], 'green', 12, bold_first=True)
    s.arrow(490, 30, 558, 40)
    s.arrow(490, 78, 558, 64)
    s.arrow(490, 130, 558, 76)
    s.text(524, 108, 'reads', 11, SOFT, 'middle')
    s.box(560, 110, 190, 40, ['the poster: four panels'], 'grey', 11)
    s.arrow(655, 84, 655, 108)
    s.box(10, 110, 230, 44, ['the hand-over: a barrier', 'between pass 1 and pass 2'], 'red', 11, bold_first=True)
    s.box(130, 176, 500, 44, ['next frame: k and 1 - k change places', 'this frame\'s pair is next frame\'s history'], 'purple', 11,
          bold_first=True)
    s.text(10, 250, 'Every target is half the output\'s width and height (ResolveExtent, scale 0.5): the poster is four of them,', 12, INK)
    s.text(10, 270, 'two by two. Each image\'s usage is every way it is used (RequiredUsage): the targets Storage, the poster', 12, INK)
    s.text(10, 290, 'Storage and CopySource, since it is blitted onto the output. The history is never shared with another image:', 12, INK)
    s.text(10, 310, 'next frame reads what it holds.', 12, INK)
    return s.html()


def motion():
    """Steps 5 and 11: a motion vector from a camera, and the pixel it leads to."""
    s = Svg(760, 300, 'l147-motion')
    s.box(10, 16, 150, 44, ['p, on the surface', 'this pixel sees'], 'grey', 11, bold_first=True)
    s.box(200, 16, 170, 44, ['last frame\'s clip position', 'previous x (p, 1)'], 'blue', 11, bold_first=True)
    s.box(410, 16, 140, 44, ['divided by its w', 'x_d, y_d: -1 to 1'], 'blue', 11, bold_first=True)
    s.box(590, 16, 160, 44, ['the viewport transform', '(x_d / 2 + 1 / 2) x width'], 'blue', 11, bold_first=True)
    s.arrow(160, 38, 198, 38)
    s.arrow(370, 38, 408, 38)
    s.arrow(550, 38, 588, 38)
    s.text(10, 92, 'Lesson 24\'s two steps give a position in pixels, the framebuffer\'s own: pixel 7 covers 7.0 to 8.0, its centre 7.5.', 12, INK)
    s.text(10, 112, 'The motion vector is that position less this pixel\'s centre; last frame\'s pixel is the position rounded down.', 12, INK)
    for k in range(6):
        x = 110 + k * 100
        s.line(x, 150, x, 210, col=SOFT)
        if k < 5:
            s.text(x + 50, 232, f'pixel {k + 4}', 11, SOFT, 'middle')
    s.line(90, 180, 630, 180, col=INK)
    s.rect(155, 175, 10, 10, 'blue', 5)
    s.text(160, 166, 'this pixel\'s centre, 4.5', 11, BLUE, 'middle')
    xp = 110 + (7.3 - 4.0) * 100
    s.rect(xp - 5, 175, 10, 10, 'red', 5)
    s.text(xp, 166, 'last frame: 7.3', 11, RED, 'middle')
    s.arrow(165, 196, xp - 6, 196)
    s.text((165 + xp) / 2, 212, 'motion vector +2.8', 11, INK, 'middle')
    s.text(10, 270, 'floor(7.3) is 7. A position of -0.6, left of the picture, rounds down to -1, off-screen; int(-0.6) is 0, on it.', 12, INK)
    return s.html()


def panels():
    """Steps 5 and 14: App B's three averages of the same samples."""
    s = Svg(760, 270, 'l147-panels')
    s.box(10, 16, 740, 40, ['every frame, one sample s a pixel: one direction to the sun\'s disc, one to the sky'], 'grey', 12)
    cols = [(10, 'purple', ['left: Lesson 138', 'its key holds the camera', 'the camera moved: start over', 'one sample\'s noise']),
            (260, 'amber', ['middle: reprojected', 'last frame\'s average', 'where the motion vector leads', 'a ghost beside each ball']),
            (510, 'green', ['right: and the depth test', 'last frame saw p there?', 'no: start over from s', 'no ghost'])]
    for x, col, lines in cols:
        s.box(x, 86, 240, 92, lines, col, 12, bold_first=True)
        s.arrow(x + 120, 56, x + 120, 84)
    s.text(10, 210, 'The running average gives each new sample 1 / (frames so far + 1) of the result (Lesson 138, Step 1), and the', 12, INK)
    s.text(10, 230, 'frames so far travel with the average, in its fourth channel: a pixel whose history is thrown away starts again', 12, INK)
    s.text(10, 250, 'at one frame.', 12, INK)
    return s.html()


def zdepth():
    """Steps 14 and 18: why a depth buffer's z is no distance to compare 1% of."""
    import math
    n, f = 0.1, 100.0
    def z(d): return f / (f - n) - f * n / ((f - n) * d)
    s = Svg(760, 230, 'l147-zdepth')
    rows = [(4.0, 'the red ball, last frame'), (5.5, 'the floor behind it')]
    s.text(10, 20, 'n = 0.1, f = 100; z = f / (f - n) - f n / ((f - n) d), Lesson 43, Step 1', 12, INK, bold=True)
    for k, (d, name) in enumerate(rows):
        y = 52 + k * 34
        s.box(10, y - 16, 210, 28, [name], 'amber' if k == 0 else 'green', 11)
        s.text(240, y + 2, f'depth along the view {d}', 12, INK)
        s.text(470, y + 2, f'z = {z(d):.6f}', 12, INK)
    dz = z(5.5) - z(4.0)
    s.text(10, 140, f'As depths, 4 and 5.5 are {100 * 1.5 / 5.5:.0f}% apart: the floor is not what last frame saw there.', 12, INK)
    s.text(10, 162, f'As stored, they differ by {dz:.6f}, under 1% of {z(5.5):.4f} ({0.01 * z(5.5):.6f}): the same surface, and the ghost stays.', 12, INK)
    s.text(10, 192, 'So the stored z goes back to a depth first: d = n f / (f - z (f - n)), Step 1\'s formula solved for d.', 12, INK)
    return s.html()
