"""Lesson 52's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l52-route')
    boxes = [(150, ['Steps 1 to 6', 'asking, measured'], 'purple'), (84, ['Step 7', 'the judge'], 'grey'),
             (92, ['Step 8', 'everywhere'], 'blue'), (92, ['Step 9', 'a format'], 'blue'), (92, ['Step 10', 'a feature'], 'blue'),
             (92, ['Step 11', 'a limit'], 'green'), (70, ['Step 12', 'run'], 'green')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def outcomes():
    """Step 1: how a test that needs something ends."""
    return flow('l52-outcomes', [
        ('start', ['a test that needs something of the GPU']),
        ('if', ['`!has`', 'FRG_REQUIRE_GPU_SUPPORT(has, why) asks first:', 'the GPU lacks what the test needs'], ['skipped, with the reason why:', 'not tested here'], 'grey', 'exit'),
        ('do', ['run: the GPU has what the test needs']),
        ('if', ['every CHECK holds', 'the code did the right thing'], ['ok'], 'green', 'exit'),
        ('do', ['FAILED: a bug, in the code or in the test'], 'red'),
    ], main_w=420, side_w=240, size=12, note='a skip is neither a pass nor a fail: the summary counts it apart').html()


def two_questions():
    """Step 2: what the GPU has, and what the device was made with."""
    s = Svg(760, 210, 'l52-two-questions')
    s.box(20, 20, 330, 110, ['What the GPU has', 'vkGetPhysicalDeviceFeatures(physical)', 'imageCubeArray: true',
                             'asked before any device exists'], 'blue', 12, bold_first=True)
    s.box(410, 20, 330, 110, ['What this device was made with', 'device.EnabledFeatures()', 'imageCubeArray: false',
                              'unless DeviceBuilder::SetImageCubeArray(true)'], 'amber', 12, bold_first=True)
    s.arrow(350, 75, 408, 75)
    s.text(379, 66, 'makes', 11, INK, 'middle')
    s.box(20, 150, 720, 44, ['A CUBE_ARRAY view needs the second: on a device made without it, the view is invalid',
                             '(VUID-VkImageViewCreateInfo-viewType-01004), however capable the GPU'], 'grey', 12)
    return s.html()


def layers():
    """Step 5: where the pretend layer sits."""
    s = Svg(760, 310, 'l52-layers')
    rows = [(['the tests', 'your engine, the kit, PlanTexture'], 'grey'),
            (['VK_LAYER_KHRONOS_validation', 'checks every call against what the layer below it says'], 'amber'),
            (['VK_LAYER_FRG_pretend', 'answers the device questions with less: FRG_PRETEND says what'], 'purple'),
            (['the driver and the GPU', 'lavapipe here: answers as it is'], 'blue')]
    y = 14
    for k, (text, col) in enumerate(rows):
        s.box(120, y, 520, 50, text, col, 12, bold_first=True)
        if k + 1 < len(rows):
            s.arrow(380, y + 50, 380, y + 68)
        y += 70
    s.text(380, y + 10, 'VK_INSTANCE_LAYERS lists them from the top: validation first, so it sees the pretend device', 12, INK, 'middle')
    return s.html()


def matrix():
    """Step 6: the test matrix, as the judge expects it, and where each bug is caught."""
    tests = ['fits a large texture, keeps its shape', 'every plan can be made', 'R32 floats where they filter',
             'R16 floats where R32 does not filter', 'a cube array with imageCubeArray', 'a cube array refused without it',
             'anisotropy within the limit', 'anisotropy off without the feature']
    worlds = ['this GPU', 'smaller', 'no anisotropy']
    want = [['runs'] * 3, ['runs'] * 3, ['runs', 'skips', 'runs'], ['skips', 'runs', 'skips'], ['runs', 'skips', 'runs'],
            ['runs'] * 3, ['runs', 'runs', 'skips'], ['runs'] * 3]
    # The bugs caught per world, from the kept run of every build in every world (renders/matrix.sh > matrix.out).
    text = (Path(__file__).resolve().parent / 'renders' / 'matrix.out').read_text().split('== the bugs caught in each world\n')[1]
    found = dict(line.strip().split(': ', 1) for line in text.splitlines() if ': ' in line)
    caught = [found[w].strip() for w in ('this', 'smaller', 'no-aniso')]
    x0, cw, y0, rh = 300, 150, 40, 26
    s = Svg(760, y0 + rh * (len(tests) + 2) + 30, 'l52-matrix')
    s.text(20, 24, 'test', 12, INK, bold=True)
    for j, w in enumerate(worlds):
        s.text(x0 + j * cw + cw / 2, 24, w, 12, INK, 'middle', bold=True)
    for i, t in enumerate(tests):
        y = y0 + i * rh
        s.text(20, y + 17, t, 12, INK)
        for j in range(3):
            run = want[i][j] == 'runs'
            s.box(x0 + j * cw + 8, y + 2, cw - 16, rh - 4, [want[i][j]], 'green' if run else 'grey', 11)
    y = y0 + len(tests) * rh + 10
    s.text(20, y + 17, 'bugs the reference tests catch', 12, INK, bold=True)
    for j in range(3):
        s.box(x0 + j * cw + 8, y + 2, cw - 16, rh - 4, [caught[j]], 'red', 11)
    s.text(380, y + rh + 26, 'measured: bugs 02 and 05 are caught only on the smaller GPU', 12, INK, 'middle')
    return s.html()


def ask_flow():
    """Step 10: the first of the two cube array tests."""
    return flow('l52-ask', [
        ('start', ['the cube array tests: one feature, two questions']),
        ('if', ['does the GPU have imageCubeArray?', 'asked of the GPU, before any device has it'], ['a device made with the feature on;', 'two cubes planned as a cube array,', 'and the image made from the plan'], 'green', 'exit'),
        ('do', ['skipped, with the reason: this GPU has no imageCubeArray'], 'grey'),
    ], main_w=400, side_w=290, size=12,
       note='the other test needs no question: on every GPU, PlanTexture refuses two cubes on a device made without it').html()
