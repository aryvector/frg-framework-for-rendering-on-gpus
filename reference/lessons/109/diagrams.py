"""Lesson 109's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l109-route')
    boxes = [(170, ['Steps 1 to 6', 'four tools, measured'], 'purple'), (80, ['Step 7', 'the file'], 'grey'),
             (150, ['Step 8', 'asking for tools'], 'blue'), (150, ['Step 9', 'reading messages'], 'green'),
             (80, ['Step 10', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def tools():
    """Step 1: what the core checks see, and what each tool adds."""
    s = Svg(760, 290, 'l109-tools')
    s.text(20, 18, 'the core checks: each call against the rules, on the CPU, as it is made', 12, INK, bold=True)
    s.box(20, 28, 720, 34, ['vkCmdFillBuffer: is the offset a multiple of 4?   vkCreateInstance: is the extension there?'],
          'grey', 11)
    s.text(20, 92, 'four tools, each off until asked for, each seeing what the core checks cannot', 12, INK, bold=True)
    rows = [('synchronization validation', 'the accesses commands make, in order:', 'two writes nothing orders (Step 2)', 'blue'),
            ('GPU-assisted validation', 'the shaders, rewritten to check themselves:', 'a write past a buffer (Step 3)', 'blue'),
            ('debug printf', 'what a shader prints, brought back to the program:', 'the values a shader had (Step 4)', 'green'),
            ('best practices', 'valid calls that are likely slow or a mistake:', 'a small buffer with memory of its own (Step 5)', 'purple')]
    for k, (name, how, sees, col) in enumerate(rows):
        y = 102 + k * 46
        s.box(20, y, 200, 38, [name], col, 11, bold_first=True)
        s.text(236, y + 16, how, 12, INK)
        s.text(236, y + 32, sees, 12, SOFT)
    return s.html()


def plan():
    """Step 8: tools asked for, the plan made of them, and how it reaches the layer."""
    s = Svg(760, 270, 'l109-plan')
    s.text(20, 18, 'asked for: BestPractices, Synchronization, Synchronization', 12, INK, bold=True)
    s.box(20, 28, 330, 70, ['PlanLayerTools', 'each tool once, in LayerTool\'s order:', 'SYNCHRONIZATION_VALIDATION, BEST_PRACTICES'],
          'blue', 11, bold_first=True)
    s.text(20, 128, 'asked for: DebugPrintf, GpuAssisted; VK_LAYER_ENABLES set', 12, INK, bold=True)
    s.box(20, 138, 330, 70, ['PlanLayerTools', 'in LayerTool\'s order:', 'GPU_ASSISTED, DEBUG_PRINTF'],
          'blue', 11, bold_first=True)
    s.arrow(352, 63, 400, 63)
    s.box(402, 28, 338, 70, ['RequestLayerTools', 'VK_KHRONOS_VALIDATION_ENABLES =', 'the names, joined by commas'], 'green',
          11, bold_first=True)
    s.arrow(352, 173, 400, 173)
    s.box(402, 138, 338, 70, ['RequestLayerTools', 'VK_LAYER_ENABLES names other tools:', 'NotSupported; nothing set'], 'red', 11,
          bold_first=True)
    s.text(20, 238, 'The layer reads the variable when an instance is made: set it before InstanceBuilder::Build, and clear it', 12,
           INK)
    s.text(20, 256, 'after (an empty plan): the variable stays set until the program removes it.', 12, INK)
    return s.html()


def message():
    """Step 9: what a messenger is given, the text of a printf message, and what each function takes."""
    s = Svg(760, 226, 'l109-message')
    s.text(20, 18, 'one message, as a messenger is given it: three things (layer 1.4.357, Step 6, case 7)', 12, INK, bold=True)
    for x, w, text, col in [(20, 170, 'severity: INFO', 'grey'), (198, 250, 'ID: VVL-DEBUG-PRINTF', 'blue'),
                            (456, 278, 'text: as below', 'green')]:
        s.box(x, 28, w, 34, [text], col, 10)
    s.text(20, 84, "A LayerListener hands on all three. The Instance's own messenger (Lesson 10) hands on the text alone.", 12, INK)
    s.text(20, 112, 'the text: no ID in it', 12, SOFT)
    for x, w, text, col in [(20, 196, 'vkQueueSubmit(): pSubmits[0]', 'grey'), (224, 170, 'DebugPrintf: line break', 'grey'),
                            (402, 150, 'invocation 2 wrote 14', 'green')]:
        s.box(x, 120, w, 32, [text], col, 10)
    s.text(20, 180, "ToolOf(ID): SYNC- at its start; BestPractices or DEBUG-PRINTF inside it; a VUID, nothing.", 12, INK, bold=True)
    s.text(20, 204, 'PrintfText: VVL-DEBUG-PRINTF only; everything after "DebugPrintf:" and its line break, further line', 12, INK)
    s.text(20, 220, 'breaks of the shader\'s own kept.', 12, INK)
    return s.html()
