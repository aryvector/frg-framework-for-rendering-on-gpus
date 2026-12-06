"""Lesson 37's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, GREEN = '#2D3748', '#718096', '#C53030', '#2F855A'


def route():
    s = Svg(760, 92, 'l37-route')
    s.box(10, 22, 150, 50, ['Steps 1 to 6', 'frames in flight'], 'purple', 11, bold_first=True)
    s.arrow(161, 47, 173, 47)
    s.box(174, 22, 120, 50, ['Step 7', 'files, and an app'], 'grey', 11, bold_first=True)
    s.arrow(295, 47, 307, 47)
    s.box(308, 22, 130, 50, ['Steps 8 to 10', 'the ring'], 'blue', 11, bold_first=True)
    s.arrow(439, 47, 451, 47)
    s.box(452, 22, 170, 50, ['Steps 11 to 21', 'the framework'], 'blue', 11, bold_first=True)
    s.arrow(623, 47, 635, 47)
    s.box(636, 22, 114, 50, ['Step 22', 'the tests'], 'green', 11, bold_first=True)
    return s.html()


def overlap():
    """Step 1: one slot against two, CPU and GPU lanes."""
    s = Svg(760, 280, 'l37-overlap')
    s.text(20, 22, 'the CPU records frame k + 1 while the GPU draws frame k: only with a second slot', 13, INK, bold=True)
    cpu_w, gpu_w = 80, 110
    for y0, title, slots in ((44, 'one slot: the CPU waits for each frame to be drawn before it records the next', 1),
                             (156, 'two slots: the CPU waits only for the frame two back', 2)):
        s.text(20, y0 + 12, title, 12, INK, bold=True)
        s.text(20, y0 + 44, 'CPU', 11, SOFT)
        s.text(20, y0 + 80, 'GPU', 11, SOFT)
        cpu_end, gpu_ends = 60, []
        for k in range(6):
            start = cpu_end
            if k >= slots:
                start = max(start, gpu_ends[k - slots])      # wait for the frame that last used this slot
            if start + cpu_w > 740: break
            gstart = max(start + cpu_w, gpu_ends[-1] if gpu_ends else 0)
            if gstart + gpu_w > 740: break
            s.box(start, y0 + 26, cpu_w, 26, [f'record {k}'], 'blue', 11)
            s.box(gstart, y0 + 62, gpu_w, 26, [f'draw {k}'], 'green', 11)
            cpu_end = start + cpu_w
            gpu_ends.append(gstart + gpu_w)
    s.text(20, 272, 'Each box is one frame\'s work; a gap in a lane is time that lane waits for the other.', 12, INK)
    return s.html()


def shared_data():
    """Step 2: one buffer for every frame's data."""
    s = Svg(760, 230, 'l37-shared-data')
    s.text(20, 22, 'one buffer for the frame number: the CPU writes frame 1\'s before the GPU has read frame 0\'s', 13, INK, bold=True)
    s.text(20, 62, 'CPU', 11, SOFT)
    s.text(20, 110, 'GPU', 11, SOFT)
    s.box(60, 44, 150, 30, ['write 0, submit 0'], 'blue', 11)
    s.box(230, 44, 150, 30, ['write 1, submit 1'], 'red', 11)
    s.box(210, 92, 250, 30, ['frame 0: busy work, then copy'], 'green', 11)
    s.arrow(305, 75, 440, 92)
    s.text(450, 86, 'the copy runs after the write of 1: it reads 1', 11, RED)
    s.text(20, 160, 'Slot 1\'s fence says nothing about frame 0, so nothing stops the second write. With a buffer per slot, frame', 12, INK)
    s.text(20, 180, '2 writes slot 0\'s buffer only after slot 0\'s fence: after frame 0 has read it. The layer does not check this:', 12, INK)
    s.text(20, 200, 'the write is the CPU\'s, through mapped memory, and synchronization validation checks the GPU\'s accesses.', 12, INK)
    return s.html()


def target():
    """Step 3: a render target shared, or one per slot."""
    s = Svg(760, 230, 'l37-target')
    s.text(20, 22, 'a render target every frame draws into: three ways', 13, INK, bold=True)
    s.box(20, 44, 230, 100, ['shared, from UNDEFINED', 'the barrier names nothing to', 'wait for: frame 1\'s change can', 'run during frame 0\'s drawing'], 'red', 12, bold_first=True)
    s.box(265, 44, 230, 100, ['shared, from its real layout', 'from COLOR_ATTACHMENT, its', 'source half is the last drawing,', 'so frame 1 waits for frame 0'], 'green', 12, bold_first=True)
    s.box(510, 44, 230, 100, ['one per slot, from UNDEFINED', 'frame 2 reuses frame 0\'s target', 'after slot 0\'s fence: the fence', 'is the wait'], 'green', 12, bold_first=True)
    s.text(20, 176, 'Shared costs one image and a barrier that waits; per slot costs an image per slot and no wait between frames,', 12, INK)
    s.text(20, 196, 'so two frames can draw at once. Lesson 36\'s depth image is the first way, with its source half set by hand.', 12, INK)
    return s.html()


def rings():
    """Step 5: two counts, two rings."""
    s = Svg(760, 226, 'l37-rings')
    s.text(20, 22, 'two counts: the slots are yours, the images the swapchain\'s', 13, INK, bold=True)
    s.text(20, 62, 'slots (2)', 12, INK)
    for k in range(2):
        s.box(135 + k * 105, 44, 95, 30, [f'slot {k}'], 'blue', 12)     # clear of the labels on the left
    s.text(20, 112, 'images (3, as in', 12, INK)
    s.text(20, 128, 'the model below)', 12, INK)
    for k in range(3):
        s.box(135 + k * 105, 94, 95, 30, [f'image {k}'], 'green', 12)
    s.text(460, 62, 'command buffer, fence, image-available', 12, INK)
    s.text(460, 78, 'semaphore, per-frame data, targets', 12, INK)
    s.text(460, 112, 'render-finished semaphore', 12, INK)
    s.text(20, 160, 'Each thing belongs to the ring whose end tells you it is free: a slot\'s fence, or an image coming back. A thing', 12, INK)
    s.text(20, 180, 'in the wrong ring is reused when the other ring says so: too early whenever the image it was last used with has', 12, INK)
    s.text(20, 200, 'not come back, as in the model below. Nothing promises an order of images that makes it safe.', 12, INK)
    return s.html()


def run_order():
    """Step 7: what Run does, in order, and which step writes each part."""
    s = Svg(760, 394, 'l37-run-order')
    s.text(20, 22, 'one run of an app: main.cpp calls Run, and Run does the rest, in this order', 13, INK, bold=True)
    rows = [
        (['main.cpp: Run<Clear>(argc, argv)', 'makes the app: its constructor declares its options'], 'grey', ''),
        (['the command line, parsed: Step 17', 'the standard options and the app\'s, into their variables'], 'blue',
         'refused: exit code 2; nothing made'),
        (['the output folder, and the log file in it: Step 18', 'every line logged so far goes in first'], 'blue', ''),
        (['Setup, the app\'s: it calls CreateDevice, Steps 13 to 16', 'its steps timed and named by RunSteps, Step 11'], 'blue',
         'a failure: no frames; Cleanup runs'),
        (['the frames, --frames of them: Step 19', 'each: the slot\'s wait, ExecuteIteration, the capture (Step 20)'], 'blue',
         'a failure: the frames stop there'),
        (['Cleanup; the app destroyed; the run summary: Step 21', 'exit code 0, or 1 if anything failed'], 'green',
         'a validation error: 1 as well'),
    ]
    y = 40
    for i, (lines, col, note) in enumerate(rows):
        s.box(20, y, 440, 46, lines, col, 12, bold_first=True)
        if note: s.text(480, y + 28, note, 12, RED if 'exit code 2' in note or 'failure' in note else INK)
        if i + 1 < len(rows): s.arrow(240, y + 47, 240, y + 57)
        y += 58
    return s.html()


def state():
    """Step 13: the State, made in order and destroyed in reverse."""
    s = Svg(760, 300, 'l37-state')
    s.text(20, 22, 'everything CreateDevice makes lives in one State, owned by the app', 13, INK, bold=True)
    made = ['the instance (and a window, with --window)', 'the surface (a window or headless)', 'the GPU, and the device',
            'its extension functions, the allocator', 'two command pools; per slot, a buffer and a fence',
            'a swapchain and semaphores, or an image per slot', 'the targets, and the capture buffer']
    for i, m in enumerate(made):
        s.box(20, 40 + i * 32, 330, 26, [m], 'blue', 12)
    s.arrow(370, 44, 370, 252)
    s.text(380, 140, 'made in this order', 12, INK)
    s.text(380, 156, '(Steps 14 to 16)', 12, INK)
    s.path('M560,252 L560,44', arrow=True)
    s.text(570, 124, 'destroyed in the', 12, INK)
    s.text(570, 140, 'reverse order, after', 12, INK)
    s.text(570, 156, 'waiting for the device', 12, INK)
    s.text(20, 284, 'Asked for before CreateDevice has made it (Device(), Allocator(), the targets ...): an assertion, a bug.', 12, RED)
    return s.html()


def three_ways():
    """Step 14: offscreen, headless surface, window."""
    s = Svg(760, 250, 'l37-three-ways')
    s.text(20, 22, 'three ways to the target a frame draws into', 13, INK, bold=True)
    cols = [
        (['no option: offscreen', 'no surface, no swapchain', "the framework's image per slot,", 'R8G8B8A8_UNORM',
          'a frame leaves it in', 'TRANSFER_SRC_OPTIMAL', 'captured; never shown'], 'green'),
        (['--headless_surface', 'VK_EXT_headless_surface:', 'a surface with no screen', 'the swapchain\'s images,',
          'B8G8R8A8_UNORM', 'left in PRESENT_SRC_KHR,', 'acquired and presented'], 'blue'),
        (['--window (GLFW)', 'a window and its surface,', 'from GLFW', 'the swapchain\'s images,', 'B8G8R8A8_UNORM',
          'left in PRESENT_SRC_KHR,', 'shown on the screen'], 'amber'),
    ]
    for i, (lines, col) in enumerate(cols):
        s.box(20 + i * 245, 40, 230, 160, lines, col, 12, bold_first=True)
    s.text(20, 226, 'The last two run the same code from the surface on.', 12, INK)
    return s.html()


def create_device():
    """Step 16: CreateDevice's six steps."""
    s = Svg(760, 150, 'l37-create-device')
    s.text(20, 22, 'CreateDevice: six steps, run by your RunSteps; the first that fails stops the rest', 13, INK, bold=True)
    names = [('instance', 'Step 14'), ('surface', 'Step 14'), ('gpu', 'Step 15'), ('device', 'Step 15'),
             ('frame resources', 'Step 16'), ('targets', 'Step 16')]
    x = 20
    for i, (n, st) in enumerate(names):
        w = 140 if n == 'frame resources' else 100
        s.box(x, 44, w, 46, [n, st], 'blue', 12, bold_first=True)
        if i + 1 < len(names): s.arrow(x + w + 1, 67, x + w + 15, 67)
        x += w + 16
    s.text(20, 120, 'The log names each: "CreateDevice: step 4 of 6, device: T ms", or "CreateDevice failed at step 3 of 6, gpu: ..."', 12, INK)
    return s.html()


def in_flight():
    """Step 19: slots over time, one slot and three."""
    s = Svg(760, 330, 'l37-in-flight')
    s.text(20, 22, 'frames over time: which slot each uses, and which frame it waits for', 13, INK, bold=True)
    w, gap, x0 = 82, 10, 96
    s.text(20, 50, 'one slot (the default): each frame waits for the one before', 12, INK, bold=True)
    s.text(20, 82, 'slot 0', 11, SOFT)
    for k in range(7):
        x = x0 + k * (w + gap)
        s.box(x, 62, w, 34, [f'frame {k}'], 'green', 11)
        if k:
            s.arrow(x - gap, 79, x, 79)
    s.text(20, 128, 'three slots, SetFramesInFlight(3): frame k uses slot k % 3, and waits only to reuse it', 12, INK, bold=True)
    for slot in range(3):
        s.text(20, 160 + slot * 44, f'slot {slot}', 11, SOFT)
    for k in range(7):
        x, y = x0 + k * (w + gap), 140 + (k % 3) * 44
        if k < 3:
            s.box(x, y, w, 34, [f'frame {k}', 'no wait'], 'blue', 10)
        else:
            s.box(x, y, w, 34, [f'frame {k}', f'waits for {k - 3}'], 'amber', 10)
            px = x0 + (k - 3) * (w + gap) + w
            s.path(f'M {px} {y + 17} L {x} {y + 17}', dashed=True)
    s.text(20, 296, 'Frames 0 to 2 use their slot first, so nothing waits; 3 to 6 each wait for the frame three back: 4 waits.', 12, INK)
    s.text(20, 316, 'After frame 6, the run waits for every slot still running, then writes "frames in flight: 3, waits: 4".', 12, INK)
    return s.html()