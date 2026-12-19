#!/usr/bin/env python3
"""Writes variants/*.patch: each one mistake made in Lesson 103's finished reference app (answer/a or answer/b, as
unmark.py writes it), as a unified diff that appvariants.py applies with git apply -p1 in the app's folder. The first two
lines of each patch say what the mistake is and which lesson it belongs to.  python3 make_variants.py"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'

# name: (lesson, what, file, old, new)
VARIANTS = {
    'a01-ordinary-rasterizer': ('103', 'the cells drawn by the ordinary rasterizer: nothing emulated on a GPU without the mode',
        'Source/Voxeliser.cpp', 'const CellsPush push{gpuConservative_ ? 0u : 1u, w};', 'const CellsPush push{0u, w};'),
    'a02-not-grown': ('103', 'emulated, each triangle drawn as it is, not grown: the test sees only the cells whose centre it covers',
        'Source/Shaders/cells.vert',
        '    if (emulated != 0u)\n    {\n        const vec2 lo   = min(min(cornerA, cornerB), cornerC) - 1.0;\n'
        '        const vec2 size = max(max(cornerA, cornerB), cornerC) + 1.0 - lo;\n'
        '        const int  k    = gl_VertexIndex - first;\n'
        '        p = lo + vec2(k == 1 ? 2.0 * size.x : 0.0, k == 2 ? 2.0 * size.y : 0.0);\n    }\n', ''),
    'a03-box-only': ('103', 'the test stops at the box: no edge axis',
        'Source/Shaders/cells.frag', '        if (dot(q - e0, inward) <= 0.0) return false;\n', ''),
    'a04-edges-only': ('103', 'the test without the box: the three edges alone',
        'Source/Shaders/cells.frag',
        '    if (max(max(a.x, b.x), c.x) <= lo.x || min(min(a.x, b.x), c.x) >= hi.x) return false;\n'
        '    if (max(max(a.y, b.y), c.y) <= lo.y || min(min(a.y, b.y), c.y) >= hi.y) return false;\n', ''),
    'a05-no-sign': ('103', 'the sign of the area left out: one winding taken for granted',
        'Source/Shaders/cells.frag', 'const float s = sign(Cross(b - a, c - a));', 'const float s = 1.0;'),
    'a06-nearest-corner': ('103', "the square's corner nearest the outside tested, not the one furthest inward",
        'Source/Shaders/cells.frag', 'inward.x > 0.0 ? hi.x : lo.x, inward.y > 0.0 ? hi.y : lo.y',
        'inward.x > 0.0 ? lo.x : hi.x, inward.y > 0.0 ? lo.y : hi.y'),
    'a07-touch-counted': ('103', 'a touch counted as an overlap: < in the edge test',
        'Source/Shaders/cells.frag', 'if (dot(q - e0, inward) <= 0.0) return false;', 'if (dot(q - e0, inward) < 0.0) return false;'),
    'a08-mode-not-asked': ('103', "the GPU's mode chained without asking whether the device has it",
        'Source/Voxeliser.cpp', '    if (gpuConservative_)\n    {\n        VkPipelineRasterizationStateCreateInfo state',
        '    if (true)\n    {\n        VkPipelineRasterizationStateCreateInfo state'),
    'a09-strip-read-as-list': ('22', 'the strip expanded as a list: three points a triangle',
        'Source/Voxeliser.cpp',
        'PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n);\n'
        '        points.insert(points.end(), strip.begin(), strip.end());\n'
        '        // The strip\'s triangles, each as the GPU\'s input assembly would make it (Lesson 22): three corners apiece.\n'
        '        for (uint32_t t = 0; t < wires_[w].triangleCount; ++t)\n'
        '            for (const uint32_t v : Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, t))',
        'PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, n);\n'
        '        points.insert(points.end(), strip.begin(), strip.end());\n'
        '        // The strip\'s triangles, each as the GPU\'s input assembly would make it (Lesson 22): three corners apiece.\n'
        '        for (uint32_t t = 0; t < wires_[w].triangleCount; ++t)\n'
        '            for (const uint32_t v : Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, n, t))'),
    'a10-wire-drawn-as-list': ('22', "the wires' pipeline with VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST",
        'Source/Voxeliser.cpp', '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP)', '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)'),
    'a11-strip-not-turned': ('22', "the strip's triangles taken as points t, t + 1, t + 2, every second one not turned round",
        'Source/Voxeliser.cpp',
        'for (const uint32_t v : Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, t))',
        'for (const uint32_t v : {t, t + 1u, t + 2u})'),
    'a12-one-byte': ('57', "every wire's add into the same byte: 1, not 1 shifted to the wire's byte",
        'Source/Shaders/cells.frag', 'imageAtomicAdd(cells, cell, 1u << (8u * wire));', 'imageAtomicAdd(cells, cell, 1u);'),
    'a13-load-add-store': ('57', 'the add as a load, an add and a store, not an atomic add',
        'Source/Shaders/cells.frag', 'imageAtomicAdd(cells, cell, 1u << (8u * wire));',
        'imageStore(cells, cell, uvec4(imageLoad(cells, cell).r + (1u << (8u * wire))));'),
    'a14-no-clear': ('57', 'the cells not cleared to 0 each frame',
        'Source/Voxeliser.cpp', '    vkCmdClearColorImage(cb, cells, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1u, &all);\n', ''),
    'a15-no-barrier': ('57', 'no barrier between the adds and the show pass that reads them',
        'Source/Voxeliser.cpp',
        '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
        '                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', ''),
    'a16-no-fragment-stores': ('57', 'fragmentStoresAndAtomics not asked of the device',
        'Source/Voxeliser.cpp', '        .Require(&VkPhysicalDeviceFeatures::fragmentStoresAndAtomics)\n', ''),
    'a17-attachment-with-format': ('103', "the cells pipeline's colour attachment of the target's format, the rendering's view null",
        'Source/Voxeliser.cpp', '.AddColorAttachment(VK_FORMAT_UNDEFINED)   // the rendering gives it no image',
        '.AddColorAttachment(TargetFormat())'),
    'a18-cells-culled': ('103', "the cells pipeline with the builder's default cull mode (back faces), not None",
        'Source/Voxeliser.cpp',
        '        .SetCullMode(Pipelines::CullMode::None)\n        .AddColorAttachment(VK_FORMAT_UNDEFINED)',
        '        .AddColorAttachment(VK_FORMAT_UNDEFINED)'),
    'a19-wires-culled': ('103', "the wires' pipeline with the builder's default cull mode (back faces), not None",
        'Source/Voxeliser.cpp',
        '        .SetCullMode(Pipelines::CullMode::None)\n        .AddColorAttachment(TargetFormat(), Pipelines::BlendMode::AlphaBlend)',
        '        .AddColorAttachment(TargetFormat(), Pipelines::BlendMode::AlphaBlend)'),
    'b01-ordinary-rasterizer': ('103', 'the right map drawn by the ordinary rasterizer: nothing emulated on a GPU without the mode',
        'Source/Slivers.cpp', 'const CountPush push{{float(kCells), 0.f}, gpuConservative_ ? 0u : 1u};',
        'const CountPush push{{float(kCells), 0.f}, 0u};'),
    'b02-not-grown': ('103', 'emulated, each sliver drawn as it is, not grown',
        'Source/Shaders/fan.vert',
        '    if (emulated != 0u)\n    {\n        const vec2 lo   = min(min(cornerA, cornerB), cornerC) - 1.0;\n'
        '        const vec2 size = max(max(cornerA, cornerB), cornerC) + 1.0 - lo;\n'
        '        const int  k    = gl_VertexIndex - first;\n'
        '        p = lo + vec2(k == 1 ? 2.0 * size.x : 0.0, k == 2 ? 2.0 * size.y : 0.0);\n    }\n', ''),
    'b03-box-only': ('103', 'the test stops at the box: no edge axis',
        'Source/Shaders/count.frag', '        if (dot(q - e0, inward) <= 0.0) return false;\n', ''),
    'b04-return-not-discard': ('103', 'a cell the sliver misses left with return, not discard',
        'Source/Shaders/count.frag', '        discard;\n', '        return;\n'),
    'b05-written-not-added': ('103', 'the count pipeline without additive blending: each fragment writes 1',
        'Source/Slivers.cpp', 'AddColorAttachment(VK_FORMAT_R16_SFLOAT, Pipelines::BlendMode::Additive)',
        'AddColorAttachment(VK_FORMAT_R16_SFLOAT, Pipelines::BlendMode::Opaque)'),
    'b06-padded': ('25', 'each sliver widened by 1 % at its rim, to close gaps the rule never leaves',
        'Source/Slivers.cpp',
        '        fan.push_back(hub);\n        fan.push_back(hub + rim[i]);\n        fan.push_back(hub + rim[(i + 1) % rim.size()]);\n',
        '        const glm::vec2 a = hub + rim[i], b = hub + rim[(i + 1) % rim.size()];\n'
        '        fan.push_back(hub);\n        fan.push_back(a + (a - b) * 0.01f);\n        fan.push_back(b + (b - a) * 0.01f);\n'),
    'b07-shrunk': ('25', 'each sliver narrowed by 1 % at its rim, so that no two share an edge',
        'Source/Slivers.cpp',
        '        fan.push_back(hub);\n        fan.push_back(hub + rim[i]);\n        fan.push_back(hub + rim[(i + 1) % rim.size()]);\n',
        '        const glm::vec2 a = hub + rim[i], b = hub + rim[(i + 1) % rim.size()];\n'
        '        fan.push_back(hub);\n        fan.push_back(a - (a - b) * 0.01f);\n        fan.push_back(b - (b - a) * 0.01f);\n'),
    'b08-fill': ('23', "the wire pipeline in polygon mode Fill",
        'Source/Slivers.cpp', '.SetPolygonMode(Pipelines::PolygonMode::Line)', '.SetPolygonMode(Pipelines::PolygonMode::Fill)'),
    'b09-point': ('23', "the wire pipeline in polygon mode Point",
        'Source/Slivers.cpp', '.SetPolygonMode(Pipelines::PolygonMode::Line)', '.SetPolygonMode(Pipelines::PolygonMode::Point)'),
    'b10-no-fill-mode-feature': ('23', 'fillModeNonSolid not asked of the device',
        'Source/Slivers.cpp', '        .Require(&VkPhysicalDeviceFeatures::fillModeNonSolid)\n', ''),
    'b11-edges-not-drawn': ('23', "the wire pipeline made and bound, its draws left out",
        'Source/Slivers.cpp', '        vkCmdDraw(cb, corners, 1u, 0u, 0u);\n    }\n', '    }\n'),
    'b12-origin-left-out': ('103', "count.frag's cell not taken less origin: the fragment's own pixel tested",
        'Source/Shaders/count.frag', 'floor(gl_FragCoord.xy) - origin;', 'floor(gl_FragCoord.xy);'),
    'b13-right-map-at-0': ('103', "the right map's viewport at (0, 0), over the left map's, its origin still (32, 0)",
        'Source/Slivers.cpp', 'SetViewport(cb, {{static_cast<int32_t>(kCells), 0}, {kCells, kCells}});',
        'SetViewport(cb, {{0, 0}, {kCells, kCells}});'),
}

def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    with tempfile.TemporaryDirectory() as tmp:
        for app in 'ab':
            subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(ANSWER / app), f'{tmp}/{app}'],
                           check=True, stdout=subprocess.DEVNULL)
        for name, (lesson, what, rel, old, new) in VARIANTS.items():
            text = Path(f'{tmp}/{name[0]}/{rel}').read_text()
            if text.count(old) != 1:
                sys.exit(f'{name}: the text to change is in {rel} {text.count(old)} times, not once')
            changed = text.replace(old, new)
            diff = difflib.unified_diff(text.splitlines(keepends=True), changed.splitlines(keepends=True),
                                        f'a/{rel}', f'b/{rel}')
            (out / f'{name}.patch').write_text(f'# Lesson {lesson}: {what}\n# ({name})\n' + ''.join(diff))
    print(len(VARIANTS), 'patches')

if __name__ == '__main__':
    main()
