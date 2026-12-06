"""Lesson 70's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l70-route')
    boxes = [(170, ['Steps 1 to 5', 'queues, measured'], 'purple'), (84, ['Step 6', 'the files'], 'grey'),
             (180, ['Steps 7 to 11', 'App A: twin-queue clouds'], 'blue'),
             (180, ['Steps 12 to 17', 'App B: the relay'], 'green'), (76, ['Step 18', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def queues():
    """Step 1: work on two queues, and two submissions to one; what orders each."""
    s = Svg(760, 250, 'l70-queues')
    s.text(20, 20, 'two queues: a compute queue beside the graphics queue', 12, INK, bold=True)
    s.text(20, 52, 'compute', 12, INK)
    s.box(110, 34, 170, 30, ['dispatch: writes A'], 'green', 12)
    s.box(290, 34, 110, 30, ['signal 1'], 'amber', 12)
    s.text(20, 98, 'graphics', 12, INK)
    s.box(110, 80, 170, 30, ['draws: other work'], 'blue', 12)
    s.box(480, 80, 110, 30, ['wait for 1'], 'amber', 12)
    s.box(600, 80, 150, 30, ['reads A'], 'blue', 12)
    s.arrow(400, 58, 490, 78)
    s.text(20, 140, 'one queue, two submissions: what this GPU can run', 12, INK, bold=True)
    s.box(110, 154, 170, 30, ['submission 1: writes A'], 'green', 12)
    s.box(290, 154, 110, 30, ['signal 1'], 'amber', 12)
    s.box(480, 154, 110, 30, ['wait for 1'], 'amber', 12)
    s.box(600, 154, 150, 30, ['submission 2: reads A'], 'blue', 12)
    s.arrow(402, 169, 478, 169)
    s.text(410, 162, 'value 1', 11, SOFT)
    s.text(20, 214, 'Neither waits for the other unless told: "Command buffer submissions to a single queue respect', 12, INK)
    s.text(20, 234, 'submission order and other implicit ordering guarantees, but otherwise may overlap or execute out of order."', 12, INK)
    return s.html()


def frames():
    """Step 3: this frame's read, and the next frame's write of the same image."""
    s = Svg(760, 212, 'l70-frames')
    s.text(20, 20, 'the next frame writes A again: it must wait for this frame\'s read', 12, INK, bold=True)
    s.box(20, 36, 150, 32, ['frame 1: write A'], 'green', 12)
    s.box(220, 36, 150, 32, ['frame 1: read A'], 'blue', 12)
    s.box(470, 36, 150, 32, ['frame 2: write A'], 'green', 12)
    s.arrow(172, 52, 218, 52)
    s.arrow(372, 52, 468, 52)
    s.text(375, 90, 'waits for value 2', 11, INK)
    s.text(20, 130, 'Or two images, A for even frames and A\' for odd: the next frame writes the one nothing still reads.', 12, INK)
    s.text(20, 152, 'The first waits for the read; the second has no read to wait for. The two images were not measured.', 12, INK)
    s.text(20, 174, 'Step 3, lines 52, 55 and 58: the layer said nothing with no wait, a wait for 2, or for 1.', 12, INK)
    s.text(20, 196, 'The rule comes from the specification, not from the layer.', 12, INK)
    return s.html()


def twin():
    """App A, frame k: the three submissions, and the timeline's two values between them."""
    s = Svg(760, 300, 'l70-twin')
    s.text(20, 22, 'frame k, App A: three submissions, one timeline', 12, INK, bold=True)
    s.text(20, 56, 'compute side', 12, INK)
    s.box(120, 38, 170, 34, ['clouds: UNDEFINED', 'to GENERAL'], 'grey', 11)
    s.box(300, 38, 200, 34, ['dispatch: the clouds', 'of time speed x k'], 'green', 11)
    s.box(510, 38, 230, 34, ['signal 2k + 1', 'at COMPUTE_SHADER'], 'amber', 11)
    s.text(20, 128, 'graphics side', 12, INK)
    s.box(120, 110, 170, 34, ['wait for 2k + 1', 'at FRAGMENT_SHADER'], 'amber', 11)
    s.box(300, 110, 200, 34, ['the sky: its fragment', 'shader samples the clouds'], 'blue', 11)
    s.box(510, 110, 230, 34, ['signal 2k + 2', 'at ALL_COMMANDS'], 'amber', 11)
    s.arrow(600, 74, 220, 108)
    s.text(20, 200, "the frame's own", 12, INK)
    s.box(120, 182, 170, 34, ['barrier: the sky\'s', 'writes, then the blit'], 'grey', 11)
    s.box(300, 182, 200, 34, ['blit the sky', 'onto the target'], 'blue', 11)
    s.box(510, 182, 230, 34, ['the target to', 'FinalLayout()'], 'grey', 11)
    s.text(20, 254, 'the host', 12, INK)
    s.box(120, 236, 380, 34, ['before frame k + 1 records: wait for 2k + 2,', 'then mark both command buffers complete'], 'purple', 11)
    s.arrow(650, 146, 480, 234, dashed=True)
    s.text(20, 290, 'Solid: the wait the sky\'s reads need. Dashed: the host\'s wait. The same queue runs the sky and the frame\'s own: a barrier.', 11, SOFT)
    return s.html()


def relay():
    """App B, lap j: the baton handed from the compute side to the graphics side and back."""
    s = Svg(760, 280, 'l70-relay')
    s.text(20, 22, 'lap j of frame k, App B: the baton, one owner at a time', 12, INK, bold=True)
    s.text(20, 62, 'compute leg', 12, INK)
    s.box(120, 40, 100, 40, ['wait: Drawn', 'of lap j - 1'], 'amber', 11)
    s.box(230, 40, 120, 40, ['acquire', 'from graphics'], 'purple', 11)
    s.box(360, 40, 140, 40, ['trace, echo, tint', '(Step 15)'], 'green', 11)
    s.box(510, 40, 120, 40, ['release', 'to graphics'], 'purple', 11)
    s.box(640, 40, 90, 40, ['signal', 'Traced'], 'amber', 11)
    s.text(20, 144, 'graphics leg', 12, INK)
    s.box(120, 122, 100, 40, ['wait:', 'Traced'], 'amber', 11)
    s.box(230, 122, 120, 40, ['acquire', 'from compute'], 'purple', 11)
    s.box(360, 122, 140, 40, ['draw the trail', 'and its echo'], 'blue', 11)
    s.box(510, 122, 120, 40, ['release', 'to compute'], 'purple', 11)
    s.box(640, 122, 90, 40, ['signal', 'Drawn'], 'amber', 11)
    s.arrow(685, 82, 175, 120)
    s.arrow(685, 164, 685, 196)
    s.text(470, 212, "lap j + 1's compute leg waits for it", 11, INK)
    s.text(20, 244, 'Traced = 12k + 2j + 1, Drawn = 12k + 2j + 2. Every wait and signal at ALL_COMMANDS: a release and an', 11, INK)
    s.text(20, 262, 'acquire happen at no stage of their own. Here both families are family 0, and the pair transfers nothing.', 11, INK)
    return s.html()


def leg():
    """App B, Step 15: the compute leg's barrier on the trail's positions, split by an event around the echo."""
    s = Svg(760, 202, 'l70-leg')
    s.text(20, 22, "the compute leg: the tint reads what the trace wrote; the echo touches neither", 12, INK, bold=True)
    s.box(20, 40, 130, 40, ['trace: writes', 'bytes 0 to 4095'], 'green', 11)
    s.box(160, 40, 90, 40, ['set the', 'event'], 'amber', 11)
    s.box(260, 40, 160, 40, ['echo: writes 4096 to', '8191 and 16384 on'], 'grey', 11)
    s.box(430, 40, 100, 40, ['wait for it', '(the same info)'], 'amber', 11)
    s.box(540, 40, 120, 40, ['tint: reads', 'bytes 0 to 4095'], 'blue', 11)
    s.box(670, 40, 70, 40, ['reset,', 'barrier'], 'amber', 11)
    for x in (150, 250, 420, 530, 660):
        s.arrow(x, 60, x + 9, 60)
    s.text(20, 112, "The set's first half: the trace's writes, at COMPUTE_SHADER. The wait's second half: the tint's reads.", 12, INK)
    s.text(20, 134, 'The echo is in neither half, so it need not wait for the trace; it must not touch bytes 0 to 4095.', 12, INK)
    s.text(20, 156, 'The reset: the legs are submitted every frame, and an event left set is found set by the next wait.', 12, INK)
    s.text(20, 178, "The barrier after it, from ALL_COMMANDS to COMPUTE_SHADER: the reset before the next leg's set.", 12, INK)
    return s.html()
