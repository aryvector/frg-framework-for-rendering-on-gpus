"""Lesson 138's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#C05621'


def route():
    s = Svg(760, 92, 'l138-route')
    boxes = [(170, ['Steps 1 to 6', 'the average, measured'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (120, ['Step 8', 'the reset'], 'blue'), (120, ['Step 9', 'the update'], 'blue'),
             (110, ['Step 10', 'the cost'], 'blue'), (80, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def noise():
    """Steps 2 and 9: the spread of the left half against the frames, measured, three ways."""
    s = Svg(760, 330, 'l138-noise')
    s.text(20, 18, 'the spread against the frames since the reset, 4 samples a frame, sky 1: make.out cases 1, 6 and 7', 12, INK, bold=True)
    x0, y0, w, h = 110, 260, 560, 210
    def X(n): return x0 + math.log2(n / 8) / 7 * w
    def Y(sd): return y0 - (math.log2(sd) - math.log2(0.004)) / (math.log2(0.08) - math.log2(0.004)) * h
    ax = x0 - 22                     # the axes start left of the first marks, so none sits on an axis
    s.line(ax, y0, x0 + w + 12, y0, col=SOFT)
    s.line(ax, y0, ax, y0 - h, col=SOFT)
    for n in (8, 32, 64, 256, 1024):
        s.line(X(n), y0, X(n), y0 + 5, col=SOFT)
        s.text(X(n), y0 + 18, f'{n:,}', 10, SOFT, 'middle')
    s.text(x0 + w / 2, y0 + 34, 'frames since the reset', 10, SOFT, 'middle')
    for sd in (0.005, 0.01, 0.02, 0.04, 0.08):
        s.line(ax - 5, Y(sd), ax, Y(sd), col=SOFT)
        s.text(ax - 8, Y(sd) + 4, f'{sd:g}', 10, SOFT, 'end')
    s.line(X(8), Y(0.149 / math.sqrt(8)), X(1024), Y(0.149 / math.sqrt(1024)), col=BLUE)
    s.line(X(8), Y(0.0497), X(1024), Y(0.0497), col=RED, dashed=True)
    # At the same frame count the marks stand side by side, so none hides another: the running average's on the left of
    # the count, the moving average's and the 8-bit history's on its right.
    for n, sd in ((8, 0.0525), (32, 0.0263), (64, 0.0187), (256, 0.0094), (1024, 0.0047)):
        s.rect(X(n) - 10, Y(sd) - 4, 8, 8, 'blue', rx=4)
    for n, sd in ((8, 0.0549), (32, 0.0496), (64, 0.0494), (256, 0.0500), (1024, 0.0502)):
        s.rect(X(n) + 2, Y(sd) - 4, 8, 8, 'red', rx=4)
    for n, sd in ((64, 0.0195), (256, 0.0137), (1024, 0.0137)):
        s.rect(X(n) + 2, Y(sd) - 4, 8, 8, 'amber', rx=1)
    s.text(X(8) + 30, Y(0.008), 'running average: 0.149 / sqrt(frames)', 11, BLUE)
    s.text(X(32), Y(0.0497) - 10, 'moving average, share 0.2: its floor, 0.0497', 11, RED)
    s.text(X(256) - 20, Y(0.0137) - 12, 'an 8-bit history: stuck at 0.0137', 11, AMBER)
    s.text(20, 318, 'Measured marks of the same frame count stand side by side: the running average left of it, the others right.', 10, SOFT)
    return s.html()


def key():
    """Steps 3 and 8: what NextAccumulationFrame decides each frame."""
    return flow('l138-key', [
        ('start', ['NextAccumulationFrame', 'the state so far, the key now, the samples of this frame']),
        ('if', ['nothing accumulated, or the key changed?', 'no frames yet; or the camera, the scene,',
                'the size or the bounces differ'],
         ['a reset: start the count', 'again from nothing, and', 'keep the new key'], 'amber', 'join'),
        ('do', ['its index: the frames so far;', 'its weight: its samples over the samples', 'so far plus its own'], 'blue'),
        ('end', ['count the frame, and its samples, into the state']),
    ], main_w=470, side_w=220,
        note='Either way the weight is taken before the frame is counted: 4 / (0 + 4) = 1 after a reset, then 1/2, 1/3, ...').html()


def cost():
    """Step 10: how FramesToReach finds the fewest frames."""
    s = flow('l138-cost', [
        ('start', ['FramesToReach', 'sigmaPerSample, samplesPerFrame, targetNoise']),
        ('do', ['the frames on paper:', '(sigma / target) squared, over the samples a frame'], 'blue'),
        ('do', ['n: their ceiling, a whole number of frames,', 'and never fewer than 1'], 'blue'),
        ('if', ['does one frame fewer already reach it?', 'n above 1, and the noise at n - 1 frames',
                'at most the target, within a relative 1e-12'], ['one frame fewer,', 'then ask again'], 'amber', 'exit'),
        ('end', ['the answer is n']),
    ], main_w=470, side_w=220,
        note='sigma 0.9, 4 samples a frame, target 0.03: frames 225.00000000000006, n 226; 225 reach it within 1e-12: 225.')
    # The loop: from the side box back into the check, from above, as flow() joins a side box into a next check.
    lh, gap, y = 18, 34, 14
    tops = []
    for lines in (2, 2, 2, 3, 1):
        tops.append((y, 16 + lh * lines)); y += 16 + lh * lines + gap
    cy, ch = tops[3]
    x1, side_w, sh_ = 760 - 220 - 10, 220, 16 + lh * 2
    sy = cy + ch / 2 - sh_ / 2
    jx = 20 + 470 - 30
    s.path(f'M{x1 + side_w / 2},{sy} L{x1 + side_w / 2},{cy - gap / 2} L{jx},{cy - gap / 2} L{jx},{cy - 2}')
    return s.html()
