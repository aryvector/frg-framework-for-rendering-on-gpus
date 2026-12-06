"""Lesson 06's figures. families is the first edition's."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

OLD = Path(__file__).resolve().parent / 'old'

def _old(i, name):
    return f'<div class="fig"><!-- diagram:{name} -->\n' + (OLD / f'{i:02d}.svg').read_text() + '</div>'

def route():
    s = Svg(760, 92, 'l06-route')
    s.box(10, 22, 140, 50, ['Steps 1 to 6', 'GPUs, families, chains'], 'purple', 11, bold_first=True)
    s.arrow(151, 47, 161, 47)
    s.box(162, 22, 140, 50, ['Step 7', 'five files'], 'purple', 11, bold_first=True)
    s.arrow(303, 47, 313, 47)
    s.box(314, 22, 140, 50, ['Steps 8 to 11', 'flags, then choosing'], 'blue', 11, bold_first=True)
    s.arrow(455, 47, 465, 47)
    s.box(466, 22, 140, 50, ['Steps 12 to 17', 'chains, builder, needs'], 'blue', 11, bold_first=True)
    s.arrow(607, 47, 617, 47)
    s.box(618, 22, 132, 50, ['Step 18', '42 of 42'], 'green', 11, bold_first=True)
    return s.html()

def families(): return _old(0, 'l06-families')
def chain():
    """Step 6's device as Lesson 10 chains it: your structure first, then the engine's feature chain."""
    s = Svg(760, 156, 'l06-chain')
    s.box(6, 24, 164, 54, ['VkDeviceCreateInfo', 'pNext'], 'blue', 12, bold_first=True)
    s.arrow(171, 51, 193, 51)
    s.box(194, 24, 180, 54, ['RayQueryFeaturesKHR', 'yours'], 'amber', 12, bold_first=True)
    s.arrow(375, 51, 397, 51)
    s.box(398, 24, 168, 54, ['Vulkan12Features', "the engine's"], 'purple', 12, bold_first=True)
    s.arrow(567, 51, 589, 51)
    s.box(590, 24, 164, 54, ['Vulkan13Features', "engine's; pNext = null"], 'purple', 12, bold_first=True)
    s.text(380, 108, 'Each structure names itself in sType; the driver follows pNext until it is null.', 13, '#2D3748', 'middle')
    s.text(380, 134, "Yours first, then the engine's: LinkExtensionStructs, with the engine's chain as its tail (Lesson 10).", 12, '#4A5568', 'middle')
    return s.html()

def bits():
    """Step 8's trace, bit by bit: the two sets, and the bits both have. The questions are the learner's to answer."""
    s = Svg(760, 170, 'l06-bits')
    names = ['bit 3: Ballot', 'bit 2: Arithmetic', 'bit 1: Vote', 'bit 0: Basic']
    rows = [('has  (0b1011)', [1, 0, 1, 1], 'green'), ('want (0b1100)', [1, 1, 0, 0], 'blue'),
            ('in both', [1, 0, 0, 0], 'purple')]
    for i, n in enumerate(names):
        s.text(230 + i * 130 + 55, 22, n, 12, '#2D3748', 'middle')
    for r, (label, row, col) in enumerate(rows):
        y = 34 + r * 42
        s.text(14, y + 21, label, 13, '#2D3748')
        for i, v in enumerate(row):
            s.box(230 + i * 130, y, 110, 32, ['1' if v else '0'], col if v else 'grey', 13)
    return s.html()

def feature():
    """Step 16: a feature is two numbers, the structure's type and the member's offset. Offsets measured here (x86-64,
    Vulkan headers 1.4.357, cl 19.51 on Windows 11; traces.cpp checks meshShader's 20 and the size): sType 0, pNext 8, taskShader 16, meshShader 20, multiviewMeshShader 24,
    primitiveFragmentShadingRateMeshShader 28, meshShaderQueries 32; 40 bytes in all."""
    s = Svg(760, 398, 'l06-feature')
    s.box(14, 12, 732, 34, ['`features.Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)`'], 'grey', 12)
    s.arrow(239, 47, 239, 70)
    s.arrow(608, 47, 608, 70)
    s.box(14, 72, 450, 52, ['which structure: its type, from kFeatureSType',
                            '`VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT`'], 'blue', 11)
    s.box(470, 72, 276, 52, ['which member: where it starts,', 'in bytes from the start: 20'], 'blue', 12)
    s.text(380, 150, 'The feature set keeps those two numbers, and whether the GPU must have the feature.', 13,
           '#2D3748', 'middle')
    s.text(14, 180, 'The structure, as its bytes lie (offsets measured on a 64-bit build):', 12, '#4A5568')
    rows = [(0, 'sType', 'grey'), (8, 'pNext  (a pointer: 8 bytes, at a multiple of 8)', 'grey'),
            (16, 'taskShader', 'purple'), (20, 'meshShader', 'green'), (24, 'multiviewMeshShader', 'purple'),
            (28, 'primitiveFragmentShadingRateMeshShader', 'purple'), (32, 'meshShaderQueries', 'purple')]
    for i, (off, name, col) in enumerate(rows):
        y = 192 + i * 22
        s.text(150, y + 15, f'offset {off}', 12, '#4A5568', 'end')
        s.box(160, y, 340, 20, [name], col, 11)
    s.text(512, 192 + 3 * 22 + 15, 'this one: VK_TRUE turns it on', 12, '#1C4532')
    s.text(14, 192 + 7 * 22 + 18, 'Each feature member is a VkBool32, 4 bytes long: 16, 20, 24 and so on.', 12, '#4A5568')
    s.text(14, 192 + 7 * 22 + 38, "Vulkan 1.0's features are counted from the start of VkPhysicalDeviceFeatures2, which holds them.",
           12, '#4A5568')
    return s.html()

