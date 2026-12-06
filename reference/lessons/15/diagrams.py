"""Lesson 15's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 92, 'l15-route')
    s.box(10, 22, 160, 50, ['Steps 1 to 8', 'the routes in, files'], 'purple', 11, bold_first=True)
    s.arrow(171, 47, 185, 47)
    s.box(186, 22, 200, 50, ['Steps 9 to 13', 'decision, names, fences, pools'], 'blue', 11, bold_first=True)
    s.arrow(387, 47, 401, 47)
    s.box(402, 22, 220, 50, ['Steps 14 to 19', 'buffers, staging, HostBuffer'], 'blue', 11, bold_first=True)
    s.arrow(623, 47, 637, 47)
    s.box(638, 22, 112, 50, ['Step 20', '27 of 27'], 'green', 11, bold_first=True)
    return s.html()


def routes():
    """Host-visible: written through the mapping. Device-local the CPU cannot see: a staging copy; without TRANSFER_DST: none (Step 1 says why)."""
    s = Svg(760, 250, 'l15-routes')
    s.text(20, 20, 'three buffers, three answers to "how do my bytes get in?"', 13, '#2D3748', bold=True)
    s.box(20, 40, 150, 46, ['your bytes', 'a span of bytes'], 'grey', 11, bold_first=True)
    s.arrow(171, 63, 250, 63)
    s.text(184, 56, 'memcpy', 11, '#2D3748')
    s.box(252, 40, 210, 46, ['a host-visible buffer', 'Buffer::Write'], 'green', 11, bold_first=True)
    s.text(476, 60, 'Direct: the CPU writes', 12, '#1C4532')
    s.text(476, 76, 'through the mapped pointer', 12, '#1C4532')
    s.box(20, 110, 150, 46, ['your bytes'], 'grey', 11)
    s.arrow(171, 133, 250, 133)
    s.text(184, 126, 'memcpy', 11, '#2D3748')
    s.box(252, 110, 120, 46, ['a staging buffer', 'host visible'], 'amber', 11, bold_first=True)
    s.arrow(373, 133, 488, 133)
    s.text(380, 126, 'vkCmdCopyBuffer', 11, '#2D3748')
    s.box(490, 110, 250, 46, ['device-local, CPU cannot see it', 'with TRANSFER_DST: Staging'], 'blue', 11, bold_first=True)
    s.box(490, 180, 250, 46, ['device-local, CPU cannot see it', 'without TRANSFER_DST: Rejected'], 'red', 11, bold_first=True)
    return s.html()






def moves():
    """A move hands the handle and the range over and leaves the source with neither."""
    s = Svg(760, 176, 'l15-moves')
    s.text(20, 20, 'Buffer second = std::move(first);', 13, '#2D3748', bold=True)
    s.box(20, 40, 220, 64, ['first, before', 'handle, allocator, range'], 'blue', 11, bold_first=True)
    s.arrow(241, 72, 300, 72)
    s.box(302, 40, 210, 64, ['second', 'handle, allocator, range'], 'green', 11, bold_first=True)
    s.box(530, 40, 210, 64, ['first, after', 'null handle, no allocator'], 'grey', 11, bold_first=True)
    s.text(20, 134, 'Each destructor gives back what its own object holds: second the range, first nothing.', 12, '#2D3748')
    s.text(20, 158, 'A move that copies the allocator pointer and the range, instead, leaves both to give it back.', 12, '#742A2A')
    return s.html()


def submit():
    """CPU records and submits; the GPU runs; the fence tells the CPU."""
    s = Svg(760, 200, 'l15-submit')
    s.text(20, 20, 'the CPU and the GPU, left to right in time', 13, '#2D3748', bold=True)
    s.text(20, 62, 'CPU', 12, '#2D3748', bold=True)
    s.text(20, 142, 'GPU', 12, '#2D3748', bold=True)
    s.box(70, 40, 170, 40, ['record commands', 'nothing runs yet'], 'blue', 11, bold_first=True)
    s.box(250, 40, 150, 40, ['Queue::Submit', 'with a fence'], 'purple', 11, bold_first=True)
    s.box(560, 40, 180, 40, ['Fence::Wait returns', 'the work is done'], 'green', 11, bold_first=True)
    s.rect(410, 52, 140, 16, 'grey', rx=2, dashed=True)
    s.text(480, 64, 'waiting', 11, '#4A5568', 'middle')
    s.arrow(325, 81, 325, 118)
    s.box(250, 120, 300, 40, ['the queue runs the command buffer'], 'amber', 11)
    s.arrow(551, 140, 640, 140)
    s.arrow(640, 140, 640, 82)
    s.text(560, 134, 'signals', 11, '#2D3748')
    s.text(20, 188, 'A command buffer is a list, written down; a queue runs it; a fence is how the CPU hears it has finished.', 12, '#2D3748')
    return s.html()






def staging():
    """Why StageUpload returns the staging buffer."""
    s = Svg(760, 162, 'l15-staging')
    s.text(20, 20, 'one ImmediateSubmit around a StageUpload, in time order', 13, '#2D3748', bold=True)
    steps = [('StageUpload: staging', 'made, bytes in,', 'copy recorded', 'blue'),
             ('it returns the', 'staging buffer', 'to you', 'purple'),
             ('submit: the', 'GPU now', 'copies', 'amber'),
             ('the fence', 'signals: the', 'copy has run', 'green'),
             ('only now may', 'the staging buffer', 'be destroyed', 'grey')]
    for i, (a, b, c, col) in enumerate(steps):
        x = 20 + i * 146
        s.box(x, 40, 136, 62, [a, b, c], col, 11)
        if i < len(steps) - 1:
            s.arrow(x + 137, 71, x + 145, 71)
    s.rect(20, 112, 3 * 146 + 136, 16, 'amber', rx=2)
    s.text(20, 146, 'the staging buffer must be alive for all of this bar: from the copy being recorded to the fence', 12, '#652B19')
    return s.html()
