"""Lesson 21's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 150, 'l21-route')
    s.box(10, 10, 170, 56, ['Steps 1 to 7', 'what a pipeline is made of'], 'purple', 11, bold_first=True)
    s.arrow(181, 38, 193, 38)
    s.box(194, 10, 170, 56, ['Steps 8 to 11', 'shader code'], 'blue', 11, bold_first=True)
    s.arrow(365, 38, 377, 38)
    s.box(378, 10, 180, 56, ['Steps 12 and 13', 'description, assembly'], 'blue', 11, bold_first=True)
    s.arrow(559, 38, 571, 38)
    s.box(572, 10, 178, 56, ['Steps 14 to 20', 'the setters'], 'blue', 11, bold_first=True)
    s.arrow(661, 67, 661, 84)
    s.box(572, 86, 178, 56, ['Steps 21 and 22', 'the checks, the hash'], 'blue', 11, bold_first=True)
    s.arrow(571, 114, 559, 114)
    s.box(378, 86, 180, 56, ['Steps 23 and 24', 'the Pipeline, and Build'], 'blue', 11, bold_first=True)
    s.arrow(377, 114, 365, 114)
    s.box(194, 86, 170, 56, ['Steps 25 and 26', 'compute; a buffer binds'], 'blue', 11, bold_first=True)
    s.arrow(193, 114, 181, 114)
    s.box(10, 86, 170, 56, ['Step 27', '50 of 50'], 'green', 11, bold_first=True)
    return s.html()


def createinfo():
    """VkGraphicsPipelineCreateInfo and what it points at."""
    s = Svg(760, 400, 'l21-createinfo')
    s.text(20, 20, 'one vkCreateGraphicsPipelines call reads all of this', 13, '#2D3748', bold=True)
    s.box(20, 36, 230, 56, ['VkGraphicsPipelineCreateInfo', 'pointers, counts, the layout'], 'purple', 11, bold_first=True)
    rows = [
        ('pStages', 'one per stage: module, entry point, constants', 'blue'),
        ('pVertexInputState', 'bindings and attributes', 'blue'),
        ('pInputAssemblyState', 'topology, primitive restart', 'blue'),
        ('pTessellationState', 'patch control points, or null', 'blue'),
        ('pViewportState', 'how many viewports and scissors', 'blue'),
        ('pRasterizationState', 'fill, culling, winding, depth bias', 'blue'),
        ('pMultisampleState', 'samples per pixel', 'blue'),
        ('pDepthStencilState', 'depth and stencil tests', 'blue'),
        ('pColorBlendState', 'per attachment: blending, write mask', 'blue'),
        ('pDynamicState', 'what is set at draw time instead', 'blue'),
    ]
    for i, (name, what, col) in enumerate(rows):
        y = 36 + i * 34
        s.box(300, y, 440, 28, [f'{name}: {what}'], col, 11)
        s.path(f'M250,64 L280,64 L280,{y + 14} L298,{y + 14}')
    s.box(20, 116, 230, 66, ['pNext', 'VkPipelineRenderingCreateInfo:', 'the attachments\' formats'], 'amber', 11, bold_first=True)
    s.arrow(135, 93, 135, 114)
    s.box(20, 210, 230, 46, ['your structures, after it', '(AddExtensionStruct)'], 'grey', 11)
    s.arrow(135, 183, 135, 208)
    s.text(20, 290, 'Every arrow is a pointer. Each', 12, '#2D3748')
    s.text(20, 308, 'structure, and each array it', 12, '#2D3748')
    s.text(20, 326, 'points at, must still be where', 12, '#2D3748')
    s.text(20, 344, 'it was when the call reads it.', 12, '#2D3748')
    s.text(20, 380, 'layout: the pipeline layout (set layouts, push-constant ranges) the shaders expect', 11, '#4A5568')
    return s.html()


def descassembly():
    """The description is data; the assembly points into it."""
    s = Svg(760, 244, 'l21-descassembly')
    s.text(20, 20, 'the description, the assembly and the call: what each holds', 13, '#2D3748', bold=True)
    s.box(20, 40, 210, 120, ['GraphicsPipelineDesc', 'vectors, strings, numbers,', 'three Vulkan states by value;', 'no pointer into itself:', 'safe to copy, keep, grow'], 'blue', 11, bold_first=True)
    s.box(300, 40, 220, 120, ['GraphicsPipelineAssembly', 'the create-info, its states,', 'pointing into the description', 'and into itself:', 'neither copied nor moved'], 'amber', 11, bold_first=True)
    s.box(560, 40, 180, 120, ['vkCreateGraphicsPipelines', 'reads every pointer once,', 'and is done with them', 'when it returns'], 'green', 11, bold_first=True)
    s.arrow(231, 100, 298, 100)
    s.arrow(521, 100, 558, 100)
    s.text(240, 92, 'Assemble', 10, '#2D3748')
    s.text(20, 190, 'The setters write only the description. Build assembles on its own stack, calls Vulkan and returns, so', 12, '#2D3748')
    s.text(20, 208, 'the assembly lives exactly as long as the one call that reads it. A copy of it would point into the original', 12, '#2D3748')
    s.text(20, 226, '(Step 2\'s trace), and a description that grew after it was made would leave it pointing at freed memory.', 12, '#2D3748')
    return s.html()


def sources():
    """Three sources of a stage's code, and what Build does with each."""
    s = Svg(760, 262, 'l21-sources')
    s.text(20, 20, 'a stage names its code in one of three ways; Build turns each into a module', 13, '#2D3748', bold=True)
    s.box(20, 40, 210, 50, ['a file', 'AddShader("lit.frag")'], 'grey', 11, bold_first=True)
    s.box(20, 110, 210, 50, ['SPIR-V words', 'AddShader(words, stage)'], 'grey', 11, bold_first=True)
    s.box(20, 180, 210, 50, ['a module of yours', 'AddShader(module)'], 'grey', 11, bold_first=True)
    s.box(280, 32, 220, 66, ['LoadShaderCode', '.spv: read and checked', 'other files: GLSL, compiled'], 'blue', 11, bold_first=True)
    s.box(550, 75, 190, 50, ['ShaderModule::Create', 'refuses words not SPIR-V'], 'blue', 11, bold_first=True)
    s.box(550, 180, 190, 50, ['used as it is', 'never destroyed by Build'], 'green', 11, bold_first=True)
    s.arrow(231, 65, 278, 65)
    s.path('M501,65 L525,65 L525,95 L548,95')
    s.path('M231,135 L525,135 L525,105 L548,105')
    s.arrow(231, 205, 548, 205)
    s.text(20, 254, 'A module Build makes is destroyed when Build returns: the pipeline no longer needs it.', 11, '#4A5568')
    return s.html()


def hashing():
    """Sorting before mixing: the order of the setter calls does not reach the hash."""
    s = Svg(760, 220, 'l21-hash')
    s.text(20, 20, 'two builders, the same pipeline, the attributes added in another order', 13, '#2D3748', bold=True)
    s.box(20, 40, 230, 50, ['first', 'location 0 at 0, then location 1 at 12'], 'grey', 11, bold_first=True)
    s.box(20, 110, 230, 50, ['second', 'location 1 at 12, then location 0 at 0'], 'grey', 11, bold_first=True)
    s.box(300, 75, 200, 50, ['sorted', 'by their fields'], 'blue', 11, bold_first=True)
    s.box(550, 75, 190, 50, ['mixed in, field by field', 'the same value'], 'green', 11, bold_first=True)
    s.path('M251,65 L275,65 L275,95 L298,95')
    s.path('M251,135 L275,135 L275,105 L298,105')
    s.arrow(501, 100, 548, 100)
    s.text(20, 192, 'A number per field, never the structures\' raw bytes: padding between their fields holds whatever was', 12, '#2D3748')
    s.text(20, 210, 'in memory, so two equal descriptions could hash differently.', 12, '#2D3748')
    return s.html()


def build():
    return flow('l21-build', [
        ('start', ['Build(device)']),
        ('if', ['does Validate report a problem?', 'a rule of Step 5 is broken'], ['InvalidArgument, listing every', 'problem; nothing was created'], 'red', 'exit'),
        ('do', ['a module for each stage: yours as it is;', 'words or a file through ShaderModule::Create']),
        ('if', ["did a stage's code fail?", 'a compile error, or words that are not SPIR-V'], ['its error, with "Could not build', 'the pipeline" added; logged where', 'it happened, not again'], 'red', 'exit'),
        ('if', ['was no layout of yours given?', 'then Build makes one'], ['vkCreatePipelineLayout from the', 'set layouts and push-constant', 'ranges; the pipeline owns it'], 'blue', 'join'),
        ('do', ['AssembleGraphicsPipeline into an assembly', 'on the stack; vkCreateGraphicsPipelines']),
        ('end', ['name it, log "Pipeline built: ...", return;', 'the modules made here are destroyed']),
    ], main_w=420, side_w=270, note='A layout of yours is kept, owned by no one. Every failure carries "Could not build the pipeline" and is logged once.')

def vertexlayout():
    """AddVertexLayoutFromReflection on the test's shader: a vec2 and a vec3, 20 bytes a vertex."""
    s = Svg(760, 190, 'l21-vertexlayout')
    s.text(20, 20, 'one vertex of the reflected layout: inputs in location order, each right after the one before', 13, '#2D3748', bold=True)
    px = 34                                                     # pixels per byte
    s.box(20, 44, 8 * px, 44, ['location 0: vec2 position', 'R32G32_SFLOAT, offset 0'], 'blue', 11, bold_first=True)
    s.box(20 + 8 * px, 44, 12 * px, 44, ['location 1: vec3 colour', 'R32G32B32_SFLOAT, offset 8'], 'purple', 11, bold_first=True)
    for b in range(0, 21, 4):
        s.text(20 + b * px, 108, str(b), 11, '#4A5568', 'middle')
    s.text(20 + 10 * px, 128, 'bytes', 11, '#4A5568', 'middle')
    s.text(20, 160, 'AddVertexLayoutFromReflection(reflected, 0, 20): one binding of stride 20, then an attribute per input,', 12, '#2D3748')
    s.text(20, 178, 'its format from its component count, its offset the sum of the widths before it.', 12, '#2D3748')
    return s.html()


def includer():
    """Step 9: who owns an included file's text, and for how long."""
    s = Svg(760, 180, 'l21-includer')
    s.text(20, 20, 'one #include "colour.glsl": who holds the text, and for how long', 13, '#2D3748', bold=True)
    s.box(20, 40, 170, 84, ['shaderc asks', 'GetInclude(requested,', 'type, requesting)'], 'grey', 11, bold_first=True)
    s.box(205, 40, 170, 84, ['your includer', 'answers with the name', 'and the text, through', 'a result pointing at both'], 'blue', 11, bold_first=True)
    s.box(390, 40, 170, 84, ['shaderc compiles', 'reading the text through', "the result's pointers"], 'amber', 11, bold_first=True)
    s.box(575, 40, 170, 84, ['ReleaseInclude(result)', 'shaderc hands the', 'answer back: done'], 'green', 11, bold_first=True)
    s.arrow(191, 82, 203, 82)
    s.arrow(376, 82, 388, 82)
    s.arrow(561, 82, 573, 82)
    s.text(20, 156, "Between the first call and the last, shaderc reads the text through the result's pointers.", 12, '#2D3748')
    return s.html()


def loadcode():
    """Step 10: LoadShaderCode's questions, in the order it asks them."""
    return flow('l21-loadcode', [
        ('start', ['LoadShaderCode(path, stage, defines)']),
        ('do', ['the path made absolute: every message from', 'here on names the whole path']),
        ('if', ['did the file fail to open?', 'nothing at that path'], ['FileNotFound, naming the full path,', 'logged once'], 'red', 'exit'),
        ('if', ['is it anything but a .spv file?', 'then it is GLSL source'], ['compiled by CompileGlsl, with the', 'defines; it logs its own success', 'or failure'], 'blue', 'exit'),
        ('if', ['is it empty, or not whole words?', 'its size is not a multiple of 4'], ['InvalidSpirv: "5 bytes is not a', 'whole number of 4-byte words"'], 'red', 'exit'),
        ('if', ['is its first word not the magic?', 'SPIR-V starts with 0x07230203'], ['InvalidSpirv: "not SPIR-V (its', 'first word is 0x64696F76, not', '0x07230203)"'], 'red', 'exit'),
        ('end', ['the ShaderCode, compiled = false;', 'log "Fragment shader loaded: ..." at Info']),
    ], main_w=420, side_w=270, note='The size is checked before the first word is read: a file of 0 to 3 bytes has no first word.')


def specslots():
    """Step 13: why the specializations are sized before the first pointer into them."""
    s = Svg(760, 200, 'l21-specslots')
    s.text(20, 20, 'two stages with constants, each pointing at its slot in out.specializations', 13, '#2D3748', bold=True)
    s.text(20, 46, 'two slots first, then the pointers', 12, '#2D3748', bold=True)
    s.box(20, 58, 150, 40, ['vertex stage', 'pSpecializationInfo'], 'blue', 11, bold_first=True)
    s.box(20, 104, 150, 40, ['fragment stage', 'pSpecializationInfo'], 'blue', 11, bold_first=True)
    s.box(240, 58, 120, 40, ['slot 0', "the vertex Info"], 'green', 11, bold_first=True)
    s.box(240, 104, 120, 40, ['slot 1', 'the fragment Info'], 'green', 11, bold_first=True)
    s.arrow(171, 78, 238, 78)
    s.arrow(171, 124, 238, 124)
    s.text(20, 168, 'The vector never grows after the first pointer', 11, '#4A5568')
    s.text(20, 184, 'is taken: both pointers stay good.', 11, '#4A5568')
    return s.html()


def asserts():
    """Step 14: what a FRG_ASSERT does in a program, and in the tests."""
    s = Svg(760, 200, 'l21-asserts')
    s.text(20, 20, 'a misuse, such as a second fragment shader: what happens after the assertion', 13, '#2D3748', bold=True)
    s.box(20, 70, 200, 56, ['FRG_ASSERT(cond, msg)', 'cond is false: it fires'], 'amber', 11, bold_first=True)
    s.box(290, 36, 210, 56, ['in a program', 'reported, and it stops there'], 'red', 11, bold_first=True)
    s.box(290, 104, 210, 56, ['in the tests', 'a handler counts it, and the', 'assertion returns'], 'blue', 11, bold_first=True)
    s.box(560, 104, 180, 56, ['the next line runs', 'the function goes on'], 'green', 11, bold_first=True)
    s.path('M221,98 L255,98 L255,64 L288,64')
    s.path('M221,98 L255,98 L255,132 L288,132')
    s.arrow(501, 132, 558, 132)
    s.text(20, 188, 'The tests count the assertions, and read the description afterwards (Lesson 05, Step 18: the handler).', 12, '#2D3748')
    return s.html()



def bindbuffer():
    """Step 26: an offset into an index buffer is counted in bytes (the draw test's six 16-bit indices)."""
    s = Svg(760, 140, 'l21-bindbuffer')
    s.text(20, 20, "BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16, 4): six 16-bit indices, 2 bytes each", 13, '#2D3748', bold=True)
    for i, v in enumerate(['3', '3', '0', '1', '2', '0']):
        read = 2 <= i <= 4
        s.box(20 + 70 * i, 40, 64, 34, [v], 'green' if read else 'grey', 12, bold_first=read)
        s.text(52 + 70 * i, 90, f'byte {2 * i}', 11, '#4A5568', anchor='middle')
    s.arrow(160, 118, 160, 78)
    s.text(172, 122, 'offset 4: a draw of 3 indices reads 0, 1, 2, the top-left triangle', 12, '#2D3748')
    return s.html()

def stencilops():
    """Step 19: one VkStencilOpState, two setters, each owning half of it."""
    s = Svg(760, 154, 'l21-stencilops')
    s.text(20, 20, 'one VkStencilOpState per face holds two separate questions', 13, '#2D3748', bold=True)
    s.box(20, 40, 340, 70, ['what to do: SetStencilOps', 'failOp, passOp, depthFailOp, compareOp'], 'blue', 11, bold_first=True)
    s.box(380, 40, 360, 70, ['with which masks: SetStencilMasks', 'compareMask, writeMask, reference'], 'purple', 11, bold_first=True)
    s.text(20, 140, 'SetStencilMasks(0x0F, 0xF0, 7), then SetStencilOps(front, back): the faces given have masks of 0.', 12, '#2D3748')

    return s.html()
