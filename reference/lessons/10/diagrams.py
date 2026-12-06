"""Lesson 10's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 92, 'l10-route')
    boxes = [(['Steps 1 to 11', 'the ideas, files'], 'purple'), (['Steps 12 to 16', 'Result, Error'], 'blue'),
             (['Steps 17 to 22', 'command line'], 'blue'), (['Steps 23 to 27', 'instance, GPU'], 'blue'),
             (['Steps 28 to 34', 'the device'], 'blue'), (['Steps 35 to 38', 'steps, needs'], 'blue'),
             (['Step 39', '74 of 74'], 'green')]
    x, w, gap = 4, 100, 9
    for i, (lines, col) in enumerate(boxes):
        s.box(x, 22, w, 50, lines, col, 11, bold_first=True)
        if i + 1 < len(boxes): s.arrow(x + w + 1, 47, x + w + gap - 1, 47)
        x += w + gap
    return s.html()


def result():
    """Result<T> holds one of two; Result<void> holds only an error."""
    s = Svg(760, 200, 'l10-result')
    s.text(20, 24, 'Result<Device>: a std::variant<Device, Error>, so exactly one of these', 13, '#2D3748', bold=True)
    s.box(20, 38, 220, 56, ['a Device', 'HasValue() is true'], 'green', 13, bold_first=True)
    s.text(262, 71, 'or', 14, '#2D3748', 'middle')
    s.box(284, 38, 220, 56, ['an Error', 'HasValue() is false'], 'red', 13, bold_first=True)
    s.box(526, 38, 214, 56, ['never both at once:', 'the variant knows which'], 'grey', 12)
    s.text(20, 130, 'Result<void>: no value to hold, so it holds only an Error', 13, '#2D3748', bold=True)
    s.box(20, 144, 300, 44, ['its code is ErrorCode::None: success'], 'green', 13)
    s.box(340, 144, 300, 44, ['any other code: a failure'], 'red', 13)
    return s.html()


def overloads():
    """Which Value() each kind of expression calls."""
    s = Svg(760, 176, 'l10-overloads')
    s.text(20, 22, 'the expression', 13, '#4A5568')
    s.text(294, 22, 'the overload chosen, and what you get', 13, '#4A5568')
    rows = [
        ('`result.Value()`', '`T& Value() &`', 'the value, to read or change', 'blue'),
        ('`borrowed.Value()`', '`const T& Value() const &`', 'borrowed is a const&: read', 'blue'),
        ('`std::move(result).Value()`', '`T&& Value() &&`', 'moved out: a Device cannot copy', 'green'),
    ]
    for i, (expr, ovl, what, col) in enumerate(rows):
        y = 34 + i * 46
        s.box(20, y, 250, 36, [expr], 'grey', 12)
        s.arrow(271, y + 18, 292, y + 18)
        s.box(294, y, 230, 36, [ovl], col, 12)
        s.text(536, y + 23, what, 12, '#2D3748')
    return s.html()


def chain():
    """Step 4's example: an error made four calls down, with a frame added at three calls on its way up."""
    s = Svg(760, 292, 'l10-chain')
    rows = [('main', 'Context("starting the renderer")', 'blue'),
            ('StartRenderer', 'FRG_TRY adds "BuildMaterial()"', 'blue'),
            ('BuildMaterial', 'Context("building the lit material")', 'blue'),
            ('LoadShaderText', 'Error(FileNotFound, path)', 'red')]
    for i, (fn, what, col) in enumerate(rows):
        y = 14 + i * 70
        s.box(20, y, 280, 50, [fn, what], col, 12, bold_first=True)
        if i: s.arrow(160, y - 1, 160, y - 18)
    s.text(172, 64 + 14, 'returned up', 11, '#4A5568')
    s.text(330, 30, 'ToString(), outermost first:', 13, '#2D3748', bold=True)
    for i, line in enumerate(['starting the renderer  (Renderer.cpp:30)', '<- BuildMaterial()  (Renderer.cpp:21)',
                              '<- building the lit material  (Renderer.cpp:15)', '<- FileNotFound: shaders/lit.frag  (Renderer.cpp:9)']):
        s.box(330, 44 + i * 36, 410, 30, ['`' + line.replace('  (', '\u00a0\u00a0(') + '`'], 'grey', 11)
    s.text(330, 210, 'Read down: what you asked for first,', 12, '#2D3748')
    s.text(330, 230, 'what actually went wrong last.', 12, '#2D3748')
    return s.html()


def sources():
    """Where an option's value comes from, in order."""
    s = Svg(760, 104, 'l10-sources')
    s.box(10, 24, 220, 56, ['1 · the command line', '--frames 3'], 'blue', 13, bold_first=True)
    s.arrow(231, 52, 262, 52)
    s.text(246, 14, 'not given', 11, '#4A5568', 'middle')   # above the arrow: the gap is narrower than the words
    s.box(264, 24, 230, 56, ['2 · its environment variable', 'FRG_FRAMES=3, if declared'], 'amber', 13, bold_first=True)
    s.arrow(495, 52, 526, 52)
    s.text(510, 14, 'not set', 11, '#4A5568', 'middle')
    s.box(528, 24, 222, 56, ['3 · its default', 'or, if required, an error'], 'grey', 13, bold_first=True)
    return s.html()


def instance():
    return flow('l10-instance', [
        ('start', ['Instance::Create(desc)']),
        ('do', ['1, 2 · ask the loader its version;', 'negotiate: the lower of it and desired']),
        ('if', ['your own two disagree:', 'desired below the minimum?'], ['InvalidArgument'], 'red', 'exit'),
        ('if', ['the loader below the floor:', 'negotiated below the minimum?'], ['LoaderTooOld'], 'red', 'exit'),
        ('do', ['3 · plan the layers, then the extensions,', 'the enabled layers\' own counted too']),
        ('if', ['a required name missing?', '(layers, then extensions)'], ['LayerMissing or ExtensionMissing,', 'naming every one missing'], 'red', 'exit'),
        ('do', ['4 · the create info: names, version,', "pNext = yours, then the messenger's"]),
        ('if', ['5 · the call:', 'does vkCreateInstance refuse?'], ['VulkanCallFailed'], 'red', 'exit'),
        ('if', ['6 · validating: the lasting messenger, from', 'the same create info: not found, or refused?'], ['VulkanCallFailed'], 'red', 'exit'),
        ('end', ['7 · one Info line; return the Instance']),
    ], note='Every exit on the right is logged once, in Create, and then returned.')


def lifetimes():
    """The Instance's members: declared in this order, destroyed in the reverse."""
    s = Svg(760, 210, 'l10-lifetimes')
    s.text(20, 22, 'declared, top to bottom', 13, '#4A5568')
    s.box(20, 34, 280, 40, ['`callback_`'], 'amber', 13)
    s.box(20, 84, 280, 40, ['`instance_`'], 'blue', 13)
    s.box(20, 134, 280, 40, ['`messenger_`'], 'purple', 13)
    s.text(320, 22, 'destroyed: the reverse', 13, '#4A5568')
    s.box(320, 34, 150, 40, ['3rd, last'], 'amber', 13)
    s.box(320, 84, 150, 40, ['2nd'], 'blue', 13)
    s.box(320, 134, 150, 40, ['1st'], 'purple', 13)
    s.box(500, 34, 240, 40, ['your callback, on the heap'], 'amber', 12)
    s.path('M620,134 L620,76', dashed=True)
    s.box(500, 134, 240, 40, ["the messenger's pUserData"], 'purple', 12)
    s.text(380, 198, 'The callback outlives everything that could still call it; moving the Instance moves only the pointer.', 12, '#2D3748', 'middle')
    return s.html()


def device():
    return flow('l10-device', [
        ('start', ['Device::Create(instance, desc)']),
        ('if', ['a feature asked for that', 'the GPU lacks?'], ['FeatureUnsupported,', 'naming each one'], 'red', 'exit'),
        ('do', ["Create's own 1.1, 1.2, 1.3 structures;", 'yours of those types merged in']),
        ('if', ['a merged field the GPU lacks,', 'or a type twice in yours?'], ['FeatureUnsupported, or', 'InvalidArgument'], 'red', 'exit'),
        ('if', ['a required extension missing?', '(selection may not have run)'], ['ExtensionMissing,', 'naming each one'], 'red', 'exit'),
        ('do', ['one queue at your priority;', "pNext = yours, then Create's chain"]),
        ('if', ['the call:', 'does vkCreateDevice refuse?'], ['VulkanCallFailed'], 'red', 'exit'),
        ('end', ['fetch queue 0; keep what was enabled;', 'one Info line; return the Device']),
    ], note='Every exit on the right is logged once, in Create, and then returned.')


def merge():
    """A caller's Vulkan12Features merged into Create's own; anything else chained in front."""
    s = Svg(760, 236, 'l10-merge')
    s.text(20, 22, 'desc.extensionStructs', 13, '#2D3748', bold=True)
    s.box(20, 32, 210, 40, ['RayQueryFeaturesKHR'], 'amber', 12)
    s.box(20, 80, 210, 40, ['Vulkan12Features (yours)'], 'amber', 12)
    s.box(20, 128, 210, 40, ['PrivateDataCreateInfo ×2'], 'amber', 12)
    s.path('M231,100 L330,100')
    s.text(280, 92, 'ORed in', 11, '#4A5568', 'middle')
    s.box(332, 80, 200, 40, ["Create's Vulkan12"], 'purple', 12)
    s.text(332, 22, "Create's own FeatureChain", 13, '#2D3748', bold=True)
    s.box(332, 32, 200, 40, ["Create's Vulkan11"], 'purple', 12)
    s.box(332, 128, 200, 40, ["Create's Vulkan13"], 'purple', 12)
    s.text(560, 42, 'each only if', 12, '#2D3748')
    s.text(560, 60, 'the version knows it', 12, '#2D3748')
    s.text(560, 78, 'and something in it', 12, '#2D3748')
    s.text(560, 96, 'was asked for', 12, '#2D3748')
    s.text(20, 196, "VkDeviceCreateInfo.pNext:  RayQuery -> PrivateData -> PrivateData -> Vulkan12 -> Vulkan13", 12, '#2D3748')
    s.text(20, 220, "yours first, in order (LinkExtensionStructs), then Create's chain as the tail; no Vulkan11 here: no multiview", 12, '#4A5568')
    return s.html()


def parse():
    return flow('l10-parse', [
        ('start', ['Arguments::Parse(words)']),
        ('if', ['--help or -h before --?'], ['HelpRequested: return,', 'checking nothing else'], 'green', 'exit'),
        ('do', ['each word in turn: --, --name, --name=value,', '--no-name, -abc, or else a positional']),
        ('if', ['unknown, twice, a bad value,', 'a value missing, one word too many?'], ['the error, logged once', 'and returned'], 'red', 'exit'),
        ('do', ['every option not given: its variable,', 'then its default']),
        ('if', ['a required one with neither?'], ['"--name is required"', 'or "missing <name>"'], 'red', 'exit'),
        ('end', ['log Describe() at Info; return the values']),
    ])


def build():
    """Build: choose a GPU unless one was named, then create."""
    s = Svg(760, 400, 'l10-build')
    s.box(20, 14, 390, 34, ['DeviceBuilder::Build(instance)'], 'grey', 14, bold_first=True)
    s.arrow(215, 49, 215, 66)
    s.box(20, 68, 390, 52, ['did SetPhysicalDevice name a GPU?', '(physicalChosen_)'], 'amber', 14, bold_first=True)
    s.text(223, 138, 'no', 12)
    s.arrow(215, 121, 215, 150)
    s.box(20, 152, 390, 52, ['describe every GPU, choose the best', '(DescribePhysicalDevice, SelectBestDevice)'], 'blue', 14)
    s.arrow(215, 205, 215, 222)
    s.box(20, 224, 390, 34, ['none suitable?'], 'amber', 14, bold_first=True)
    s.text(223, 276, 'no', 12)
    s.arrow(215, 259, 215, 288)
    s.box(20, 290, 390, 52, ['its queue family, from ScoreDevice;', 'log "Selected ..." at Info'], 'blue', 14)
    s.arrow(215, 343, 215, 360)
    s.box(20, 362, 720, 32, ['Device::Create(instance, desc)'], 'green', 14)
    s.arrow(411, 94, 458, 94)
    s.text(420, 86, 'yes', 12)
    s.box(460, 68, 280, 70, ['use that GPU; unless', 'SetQueueFamily named a family,', 'judge it once to find one'], 'blue', 13)
    s.arrow(690, 139, 690, 360)
    s.text(698, 250, 'suitable', 12)
    s.arrow(411, 241, 458, 241)
    s.text(420, 233, 'yes', 12)
    s.box(460, 196, 160, 90, ['NoSuitableDevice,', 'with the reason', 'for each GPU judged'], 'red', 12)
    s.arrow(540, 139, 540, 194)
    s.text(548, 172, 'not suitable', 12)
    return s.html()


def memory():
    """FindMemoryType's two tests on each type, from type 0."""
    s = Svg(760, 190, 'l10-memory')
    s.text(20, 22, 'typeBits (from the buffer)', 13, '#2D3748')
    types = [('type 0', '1', 'device-local', False), ('type 1', '1', 'host-visible, coherent', True),
             ('type 2', '0', 'host-visible, coherent', True), ('type 3', '1', 'host-visible, coherent,|cached', True)]
    for i, (name, bit, props, has) in enumerate(types):
        x = 20 + i * 184
        s.box(x, 32, 170, 30, [f'{name}: bit {bit}'], 'blue' if bit == '1' else 'grey', 12)
        s.box(x, 70, 170, 44, props.split('|'), 'green' if has else 'grey', 11)
    s.text(20, 140, 'Asked for host-visible and coherent: type 0 lacks them, type 1 has its bit and both, so 1 is the answer.', 12, '#2D3748')
    s.text(20, 162, 'Type 2 has them but typeBits rules it out; type 3 fits too, cached as well: found only by walking backwards.', 12, '#2D3748')
    s.text(20, 182, 'An example GPU; the course machine has one type, with all four properties.', 12, '#4A5568')
    return s.html()


def narrow():
    """Step 18: the widest type first, then the declared one."""
    s = Svg(760, 196, 'l10-narrow')
    s.text(20, 22, '--frames 5000000000, declared as an int (Int32)', 13, '#2D3748', bold=True)
    s.box(20, 36, 220, 54, ['read into 64 bits:', 'the whole text? yes'], 'green', 12)
    s.arrow(241, 63, 268, 63)
    s.box(270, 36, 220, 54, ['fits in an int32_t?', '5000000000 > 2147483647: no'], 'red', 12)
    s.arrow(491, 63, 518, 63)
    s.box(520, 36, 220, 54, ['"--frames: 5000000000 is out', 'of range for a 32-bit whole number"'], 'red', 11)
    s.text(20, 120, 'Stored in an int without that check, 5000000000 becomes 705032704: the bits that do not fit are dropped.', 12, '#742A2A')
    s.text(20, 142, 'Read into 64 bits first, it arrives whole, and comparing it with the 32-bit limits catches it.', 12, '#1C4532')
    s.text(20, 164, '"3x": from_chars reads the 3 and stops; Whole asks whether it reached the end, and it did not.', 12, '#2D3748')
    s.text(20, 186, 'A range comes last, on the value that fits: "--frames must be from 1 to 1000, got 0".', 12, '#2D3748')
    return s.html()


def help():
    """Step 22: the help's two columns, from Step 8's program."""
    lines = ['shadows \u2014 Traced shadows, from lesson 129', '', 'Usage: shadows [options]', '', 'Options:',
             '  -o, --out <path>        Where to write the image (default: frame.png)',
             '      --frames <number>   How many frames to render, 1 to 1000 (default: 1)',
             '      --own               Plan from this GPU\'s own measurements',
             '      --mistake <choice>  Draw with a planted mistake: none, stage or access',
             '                          (default: none)',
             '  -h, --help              Show this help and exit']
    ch = 6.6                                            # px per character of 11 px monospace, measured
    s = Svg(760, 268, 'l10-help')
    x0, y0, lh = 16, 34, 17
    s.rect(x0 + 26 * ch - 2, 108, 2, 106, 'amber', rx=0)
    s.rect(x0 + 80 * ch, 108, 2, 106, 'red', rx=0)
    for i, t in enumerate(lines):
        if t:
            s.parts.append(f'<text x="{x0}" y="{y0 + i * lh}" font-size="11" font-family="JetBrains Mono, DejaVu Sans Mono, monospace" '
                           f'xml:space="preserve" fill="#2D3748">{t.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")}</text>')
    s.text(20, 232, 'Amber: the description column, two past the widest left column (24 here, of at most 28).', 12, '#652B19')
    s.text(20, 252, 'Red: 80 characters. "(default: none)" would cross it, so it wraps, and starts again at the column.', 12, '#742A2A')
    return s.html()


def layout():
    """Step 30: VkPhysicalDeviceVulkan12Features in memory, on this machine."""
    s = Svg(760, 150, 'l10-layout')
    s.text(20, 22, 'VkPhysicalDeviceVulkan12Features: 208 bytes (sizeof), measured with MSVC 19.51 on x64', 13, '#2D3748', bold=True)
    x, w = 20, 720
    scale = w / 208
    s.rect(x, 34, 16 * scale, 40, 'grey', rx=2)
    s.text(x + 8 * scale, 58, 'header', 11, '#2D3748', 'middle')
    s.rect(x + 16 * scale, 34, 188 * scale, 40, 'green', rx=2)
    s.text(x + 110 * scale, 58, '47 VkBool32 fields: bytes 16 to 203', 12, '#1C4532', 'middle')
    s.rect(x + 204 * scale, 34, 4 * scale, 40, 'red', rx=2)
    s.text(20, 98, 'sType (4 bytes), 4 bytes of padding, pNext (8): the header. Then the fields, 4 bytes each, to byte 204.', 12, '#2D3748')
    s.text(20, 118, 'Red: 4 bytes of padding, so that the size is a multiple of 8, the alignment of pNext.', 12, '#742A2A')
    s.text(20, 138, 'From offsetof(first field) to offsetof(last field) + 4 is the 47 fields; to sizeof would be 48.', 12, '#2D3748')
    return s.html()


def steps():
    """Step 35: three steps joined with &&, the second failing."""
    s = Svg(760, 196, 'l10-steps')
    s.text(20, 22, 'return A() && B() && C();   with B failing', 13, '#2D3748', bold=True)
    s.box(20, 36, 200, 56, ['A() runs', 'Ok: true'], 'green', 13, bold_first=True)
    s.arrow(221, 64, 268, 64)
    s.text(244, 56, '&&', 12, '#2D3748', 'middle')
    s.box(270, 36, 200, 56, ['B() runs', 'logs its error; false'], 'red', 13, bold_first=True)
    s.arrow(471, 64, 518, 64, dashed=True)
    s.text(494, 56, '&&', 12, '#4A5568', 'middle')
    s.box(520, 36, 220, 56, ['C() never runs', 'the left side was false'], 'grey', 13, bold_first=True, dashed=True)
    s.arrow(370, 93, 370, 118)
    s.box(170, 120, 400, 40, ['false becomes Result<void>: StepFailed, at this line'], 'amber', 13)
    s.text(20, 184, 'Each Result turns into a bool for the built-in &&; the bool it gives turns back into a Result<void>.', 12, '#4A5568')
    return s.html()


def askable():
    """Step 36: which feature structures one query may show this GPU."""
    s = Svg(760, 236, 'l10-askable')
    s.text(20, 22, 'Asked: robustBufferAccess (1.0), shaderFloat16 (1.2), clustercullingShader (VK_HUAWEI_cluster_culling_shader)', 12, '#2D3748', bold=True)
    s.box(20, 40, 195, 56, ['VkPhysicalDeviceFeatures2', 'the head: 1.0 features inside'], 'blue', 12, bold_first=True)
    s.arrow(216, 68, 243, 68)
    s.text(230, 60, 'pNext', 11, '#4A5568', 'middle')
    s.box(245, 40, 240, 56, ['VkPhysicalDeviceVulkan12Features', 'its version: the GPU knows it'], 'blue', 12, bold_first=True)
    s.box(520, 40, 220, 56, ['ClusterCulling...HUAWEI', 'its extension: absent'], 'grey', 12, bold_first=True, dashed=True)
    s.text(630, 116, 'not chained', 12, '#742A2A', 'middle')
    s.box(20, 136, 465, 40, ['one vkGetPhysicalDeviceFeatures2 fills the chained structures'], 'green', 12)
    s.box(520, 136, 220, 40, ['its features: missing'], 'red', 12)
    s.text(20, 204, 'A structure the GPU cannot know is never shown to it: its extension missing, or its Vulkan version above the GPU\'s.', 12, '#2D3748')
    s.text(20, 224, 'Each required feature is then read at its offset: in the head for 1.0, in its own structure otherwise.', 12, '#2D3748')
    return s.html()


def table():
    """Step 38: kDeviceFunctions says where each pointer lives in DeviceFunctions."""
    s = Svg(760, 232, 'l10-table')
    s.text(20, 22, 'kDeviceFunctions (generated)', 13, '#2D3748', bold=True)
    s.text(20, 40, 'name; the extension; the offset', 12, '#4A5568')
    rows = [('vkCmdDrawMeshTasksEXT', 'VK_EXT_mesh_shader, offset a'), ('vkCmdDrawMeshTasksIndirectEXT', 'VK_EXT_mesh_shader, offset b'),
            ('vkCmdSetLineStippleEnableEXT', 'VK_EXT_extended_dynamic_state3, offset c')]
    for i, (n, e) in enumerate(rows):
        s.box(20, 52 + i * 46, 310, 40, [n, e], 'purple', 11, bold_first=True)
    s.text(410, 22, 'DeviceFunctions after Load', 13, '#2D3748', bold=True)
    s.text(410, 40, 'on a device made with VK_EXT_mesh_shader', 12, '#4A5568')
    s.box(410, 52, 330, 40, ['at a: the function'], 'green', 12)
    s.box(410, 98, 330, 40, ['at b: the function'], 'green', 12)
    s.box(410, 144, 330, 40, ['at c: null (its extension not enabled)'], 'grey', 12)
    for i in range(3): s.arrow(331, 72 + i * 46, 408, 72 + i * 46)
    s.text(20, 216, 'One loop: for each entry, vkGetDeviceProcAddr(device, name), copied into the struct at the entry\'s offset.', 12, '#2D3748')
    return s.html()
