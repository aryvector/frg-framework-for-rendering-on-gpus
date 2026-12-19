#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in a reference app (answer/a or answer/b, as after its last
step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

I = 'Inspector.cpp'; C = 'Shaders/check.comp'; G = 'Shaders/generate.comp'; V = 'Shaders/shape.vert'
F = 'Fireflies.cpp'; H = 'Fireflies.hpp'; M = 'Shaders/meadow.frag'
CULL = 'const bool visible = distance(o.centre, clamp(o.centre, region.lo, region.hi)) <= o.radius;'
BARRIER = '''                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
                                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
'''
PRINTF_LINE = '''             SetEnvironment("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT");
'''
PRINTF_STEP = '''        {"printf", [&] {
             // Before the instance, which CreateDevice makes: the layer reads this as it is made.
''' + PRINTF_LINE + '''             return Ok();
         }},
'''
# name: (lesson, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # ---- App A, the check (this lesson)
    'a01-range-strict': ('107', "the range's end compared with <", [
        (C, 'return cmd[c].w + cmd[c].y <= listSize;', 'return cmd[c].w + cmd[c].y < listSize; ')]),
    'a02-empty-range-checked': ('107', "an empty draw's range checked", [
        (C, '    if (cmd[c].y == 0u) return true;\n    return cmd[c].w', '    return cmd[c].w')]),
    'a03-neighbours-only': ('107', 'each command compared with its neighbours only', [
        (C, 'if (o != c && cmd[o].y != 0u &&', 'if ((o + 1u == c || c + 1u == o) && cmd[o].y != 0u &&')]),
    'a04-ids-against-list': ('107', "the ids compared with the list's size", [
        (C, 'if (instances[i] >= objectCount) return false;', 'if (instances[i] >= listSize) return false;')]),
    'a05-verdict-never-red': ('107', 'the verdict never red', [
        (C, '    if (p.y == 0u && !(range && overlap && ids)) colour = kRange;\n', '')]),
    'a06-ids-to-range-end': ('107', "the ids read to the range's end, past the list", [
        (C, 'const uint end = min(cmd[c].w + cmd[c].y, listSize);', 'const uint end = cmd[c].w + cmd[c].y;')]),
    'a07-empty-own-overlap': ('107', 'an empty command tested for overlap', [
        (C, '    if (cmd[c].y == 0u) return true;\n    for (uint o', '    for (uint o')]),
    'a08-empty-other-overlap': ('107', 'the other command of a pair not tested for being empty', [
        (C, 'if (o != c && cmd[o].y != 0u && ', 'if (o != c && ')]),
    'a09-touch-is-overlap': ('107', 'a touch counted as an overlap: <= in the overlap test', [
        (C, 'cmd[c].w < cmd[o].w + cmd[o].y && cmd[o].w < cmd[c].w + cmd[c].y',
            'cmd[c].w <= cmd[o].w + cmd[o].y && cmd[o].w <= cmd[c].w + cmd[c].y')]),
    'a10-verdict-only-when-broken': ('107', 'the verdict written only when a rule fails', [
        (C, '    imageStore(report, ivec2(p), colour);',
            '    if (p.y != 0u || colour != kFine) imageStore(report, ivec2(p), colour);')]),
    'a11-no-store': ('107', 'the report never written', [
        (C, '    imageStore(report, ivec2(p), colour);', '')]),
    'a12-live-reads-card': ('107', "the live report's set given the card's buffer", [
        (I, '''        .WriteBuffer(1, draws_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), liveSet_);''', '''        .WriteBuffer(1, card_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), liveSet_);''')]),
    'a13-no-barrier-to-check': ('107', "the barrier after the generator not reaching the check's stage", [
        (I, BARRIER, '''                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,
''')]),
    'a14-no-readback': ('107', 'the draws never read back', [
        (I, '    if (frame.Index() > 0u)\n        if (auto read = ReadBack(); !read)\n            return read;\n', '')]),
    'a15-readback-whole-room': ('107', "the list read back to the end of its room, not to the header's listSize", [
        (I, 'left.instances + std::min(left.listSize, 64u)', 'left.instances + 64u')]),
    'a17-no-host-read-barrier': ('107', "no barrier from the generator's writes to the CPU's read", [
        (I, '''    // And by the CPU, a frame on: the first link of a read-back's chain.
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '')]),
    'a18-no-mistake-option': ('107', 'the option --mistake never declared', [
        (I, '''    AddChoiceOption("mistake", "A mistake the generator makes: count (command 1 one instance too many) or late "
                               "(every range one count late)",
                    ChoiceTable<Mistake>{{"none", Mistake::None}, {"count", Mistake::Count}, {"late", Mistake::Late}},
                    mistake_, "none");
''', '')]),
    'a41-no-range-rule': ('107', 'the range never broken', [
        (C, 'return cmd[c].w + cmd[c].y <= listSize;', 'return true;                           ')]),
    'a42-no-ids-rule': ('107', 'the ids never broken', [
        (C, 'if (instances[i] >= objectCount) return false;', '')]),
    'a16-mistake-ignored': ('107', '--mistake count does nothing: every count written as counted', [
        (G, 'const uint count = region.mistake == kCount && m == 1u ? counts[m] + 1u : counts[m];',
            'const uint count = counts[m];')]),
    # ---- App A, culling (Lesson 85)
    'a20-centre-only': ('85', "the centre alone tested against the window", [
        (G, CULL, 'const bool visible = o.centre == clamp(o.centre, region.lo, region.hi);')]),
    'a21-grown-window': ('85', 'the centre tested against the window grown by the radius', [
        (G, CULL, 'const bool visible = o.centre == clamp(o.centre, region.lo - o.radius, region.hi + o.radius);')]),
    'a22-no-culling': ('85', 'every object kept', [
        (G, CULL, 'const bool visible = true;')]),
    'a23-readback-centre-only': ('85', "the CPU's visible objects from the centre alone, the shader's from the bounds", [
        (I, 'return glm::distance(o.centre, nearest) <= o.radius;', 'return o.centre == nearest;')]),
    # ---- App A, generation (Lesson 93)
    'a30-scan-inclusive': ('93', 'each range started after its own count too: an inclusive prefix sum', [
        (G, 'const uint first = region.mistake == kLate ? run + counts[m] : run;', 'const uint first = run + counts[m];')]),
    'a31-ranges-at-zero': ('93', 'every command written with a first instance of 0', [
        (G, 'cmd[m] = Command(kVertexCount[m], count, kFirstVertex[m], first);',
            'cmd[m] = Command(kVertexCount[m], count, kFirstVertex[m], 0u);')]),
    'a32-no-barrier-after-count': ('93', 'no barrier() between counting and the prefix sum', [
        (G, '    if (visible) atomicAdd(counts[o.mesh], 1u);\n    barrier();\n', '    if (visible) atomicAdd(counts[o.mesh], 1u);\n')]),
    'a33-cursor-from-zero': ('93', "every mesh's objects placed from slot 0", [
        (G, 'cursor[m] = first;', 'cursor[m] = 0u;')]),
    'a34-barrier-draw-only': ('93', "the barrier after the generator not reaching the vertex shader", [
        (I, BARRIER, '''                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,
''')]),
    'a35-list-size-not-written': ('93', 'the header never given the list size', [
        (G, '        listSize = run;\n', '')]),
    'a36-no-multi-draw-feature': ('93', 'the device made without multiDrawIndirect', [
        (I, '''                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
''', '')]),
    'a37-no-first-instance-feature': ('93', 'the device made without drawIndirectFirstInstance', [
        (I, '''                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);''',
            '''                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect);''')]),
    'a38-no-indirect-usage': ('93', "the draws' buffer made without indirect-buffer usage", [
        (I, '''VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,
                                          "draws")''', '''VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                          "draws")''')]),
    'a40-no-compute-asked': ('93', 'the device not asked for a queue family that can dispatch', [
        (I, 'features.ComputeOperations()\n                 .Require', 'features.Require')]),
    'a43-draw-from-byte-zero': ('93', "the draw's commands read from the buffer's first byte, the header", [
        (I, 'offsetof(Draws<64>, cmd), kMeshes', '0u, kMeshes')]),
    'a39-slot-as-object': ('93', "the instance's number taken as the object, the list not read", [
        (V, 'const uint object = instances[gl_InstanceIndex];', 'const uint object = uint(gl_InstanceIndex);')]),
    # ---- App B, printf (this lesson)
    'b01-printf-not-enabled': ('107', "the layer's debug printf never switched on", [
        (F, PRINTF_STEP, '')]),
    'b02-printf-enabled-late': ('107', "the layer's debug printf switched on after the device, and its instance, are made", [
        (F, PRINTF_STEP, ''),
        (F, '{"messenger", [&] { return MakeMessenger(); }},',
            '{"messenger", [&] { SetEnvironment("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT"); return MakeMessenger(); }},')]),
    'b08-new-variable': ('107', "the layer's newer variable set instead, VK_LAYER_PRINTF_ENABLE to 1", [
        (F, PRINTF_LINE, '''             SetEnvironment("VK_LAYER_PRINTF_ENABLE", "1");
''')]),
    'b03-print-every-pixel': ('107', 'a line printed for every firefly at every pixel', [
        (M, '        if (any(isinf(add)) || any(isnan(add)))\n', '')]),
    'b04-print-when-near': ('107', 'a line printed wherever the squared distance is below 1', [
        (M, 'if (any(isinf(add)) || any(isnan(add)))', 'if (r2 < 1.0)')]),
    'b05-xy-swapped': ('107', "the pixel read out of the line with x and y swapped", [
        (F, '&r.x, &r.y, &r.firefly, &r.r2', '&r.y, &r.x, &r.firefly, &r.r2')]),
    'b06-marker-filled': ('107', 'the marker a filled patch, not a frame', [
        (F, 'Rect(r.x - 8, r.y - 6, 2u, 13u), Rect(r.x + 7, r.y - 6, 2u, 13u)',
            'Rect(r.x - 8, r.y - 6, 17u, 13u), Rect(r.x + 7, r.y - 6, 2u, 13u)')]),
    'b07-reports-dropped': ('107', 'the reports thrown away before they are kept for the frame', [
        (F, '    marked_ = std::move(heard_);\n    heard_.clear();\n', '    heard_.clear();\n')]),
    # ---- App B, the messenger (Lesson 10)
    'b10-messenger-no-info': ('10', "the app's messenger asking for warnings and errors only", [
        (F, 'info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;',
            'info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;')]),
    'b11-messenger-general-only': ('10', "the app's messenger asking for the general type, not validation", [
        (F, 'info.messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;',
            'info.messageType     = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;')]),
    'b12-messenger-not-destroyed': ('10', "the app's messenger never destroyed", [
        (F, '        if (destroy != nullptr)\n            destroy(Instance().Handle(), messenger_, nullptr);\n', '')]),
    'b13-no-user-data': ('10', "the messenger made without the app as its user data", [
        (F, 'info.pUserData       = this;  ', 'info.pUserData       = nullptr;')]),
    'b14-callback-returns-true': ('10', "the callback returning VK_TRUE", [
        (F, 'return VK_FALSE;   // never stop the call the layer was in', 'return VK_TRUE;')]),
    # ---- App B, the address (Lesson 75)
    'b20-struct-28-bytes': ('75', "the app's Firefly without its last four bytes: 28 bytes against the shader's 32", [
        (H, '        float     unused;     ///< std430 rounds the struct up to a multiple of 16 bytes\n', ''),
        (F, 'static_assert(sizeof(Fireflies::Firefly) == 32u, "the shader\'s Firefly is 32 bytes");', ''),
        (F, 'colour, 0.f};', 'colour};')]),
    'b21-no-address-usage': ('75', "the fireflies' buffer made without SHADER_DEVICE_ADDRESS usage", [
        (F, 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT')]),
    'b22-no-address-feature': ('75', 'the device made without bufferDeviceAddress', [
        (F, '''             features.Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceFeatures::shaderInt64);''',
            '''             features.Require(&VkPhysicalDeviceFeatures::shaderInt64);''')]),
    'b23-no-int64-feature': ('75', 'the device made without shaderInt64', [
        (F, '''             features.Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceFeatures::shaderInt64);''',
            '''             features.Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);''')]),
    'b24-push-range-vertex-stage': ('75', "the push-constant range declared for the vertex stage", [
        (F, '.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Push))',
            '.AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push))')]),
    'b25-count-47': ('75', 'a count of 47 pushed', [
        (F, 'const Push push{address_, kCount,', 'const Push push{address_, kCount - 1u,')]),
    'b26-reference-in-push-block': ('75', 'the push block holding the reference itself: no cast in the shader', [
        (M, '    uint64_t fireflies;   // the fireflies\' address', '    Fireflies fireflies;  // the fireflies\' address'),
        (M, '    Fireflies list = Fireflies(push.fireflies);', '    Fireflies list = push.fireflies;')]),
    'b27-address-of-second': ('75', "the address pushed one firefly on: the fireflies' plus 32", [
        (F, 'const Push push{address_, kCount,', 'const Push push{address_ + 32u, kCount,')]),
    # The padding: the buffer's own address need not be a multiple of 16 (on an AMD RX 9070 XT, a build-input buffer
    # in the framework's tests came at one ending ...6cc).
    'b28-not-rounded': ('75', "the fireflies at the buffer's own address, not rounded up to a multiple of 16", [
        (F, '    address_ = (first + 15u) / 16u * 16u;', '    address_ = first;')]),
    'b29-written-at-0': ('75', "the fireflies written at the buffer's byte 0, while the address is the rounded one", [
        (F, 'std::span(all)), address_ - first);', 'std::span(all)));')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    states = {}
    for name, (topic, words, edits) in VARIANTS.items():
        key = name[0]
        if key not in states:
            d = Path(tempfile.mkdtemp()) / key
            subprocess.run([sys.executable, UNMARK, str(ANSWER / key), str(d)], check=True, capture_output=True)
            states[key] = d
        src = states[key] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n'
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
