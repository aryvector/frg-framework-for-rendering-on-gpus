#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

A = 'Harbour.cpp'; AS = 'Shaders/cull.comp'; B = 'Telescope.cpp'; BS = 'Shaders/generate.comp'
COUNT = ('        const uint32_t boat = words[4u + slot];\n        if (boat < kBoats)\n            ++times[boat];\n'
         '        else\n            ++strays;\n')
VARIANTS = {
    # App A, Harbour
    'a01-slot-by-slot': ('112', 'the list compared slot by slot with the reference\'s, the boats to keep in number order', [
        (A, '    uint32_t strays = 0u;\n',
            '    uint32_t strays = 0u;\n    std::vector<uint32_t> due;\n    for (uint32_t i = 0; i < kBoats; ++i)\n'
            '        if (Reference(boats_[i], beam_.planes) == Should::Keep)\n            due.push_back(i);\n'),
        (A, COUNT,
            '        const uint32_t boat = words[4u + slot];\n        if (boat >= kBoats)\n            ++strays;\n'
            '        else if (slot < due.size() && due[slot] == boat)\n            ++times[boat];\n')]),
    'a02-whether-not-how-many': ('112', 'whether a boat is in the list, not how many times', [
        (A, '            ++times[boat];\n', '            times[boat] = 1u;\n')]),
    'a03-only-missing': ('112', 'only missing boats looked for: a boat in the list counts as fine', [
        (A, '        if (times[i] > 1u)\n            v = Verdict::Twice;\n        else if (should == Should::Either)',
            '        if (should == Should::Either)'),
        (A, '            v = times[i] == 1u ? Verdict::Kept : Verdict::Missing;',
            '            v = times[i] >= 1u ? Verdict::Kept : Verdict::Missing;'),
        (A, '            v = times[i] == 0u ? Verdict::Culled : Verdict::Extra;', '            v = Verdict::Culled;')]),
    'a04-compared-exactly': ('53', 'the reference compared exactly: no band', [
        (A, '        const double bound = 10.0 * u * size;', '        const double bound = 0.0 * u * size;')]),
    'a05-guessed-tolerance': ('53', 'a guessed tolerance, a twentieth of a unit, for the band', [
        (A, '        const double bound = 10.0 * u * size;', '        const double bound = 0.05 + 0.0 * u * size;')]),
    'a06-centre-alone': ('85', 'the centre alone tested, not the sphere: the radius left out', [
        (AS, 'q.w < -b.radius)', 'q.w < 0.0)')]),
    'a07-opengl-near': ('85', 'the near plane as OpenGL\'s, row 3 + row 2, not row 2', [
        (A, 'Plane(rows[2]),', 'Plane(rows[3] + rows[2]),')]),
    'a08-no-top': ('85', 'the top plane left out: the bottom plane given twice', [
        (A, 'Plane(rows[3] + rows[1]),', 'Plane(rows[3] - rows[1]),')]),
    'a09-no-far': ('85', 'the far plane left out: the near plane given twice', [
        (A, 'Plane(rows[3] - rows[2])', 'Plane(rows[2])')]),
    'a10-count-not-reset': ('85', 'the count never set back to 0: no fill', [
        (A, '    vkCmdFillBuffer(cb, list_->Handle(), 0u, sizeof(uint32_t), 0u);\n', '')]),
    'a11-slot-is-number': ('85', 'the slot the boat\'s own number, no atomicAdd', [
        (AS, '    uint slot = atomicAdd(count, 1u);', '    uint slot = boat;')]),
    'a12-no-fill-barrier': ('85', 'no barrier from the fill to the culling', [
        (A, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
            '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n',
            '')]),
    'a13-planes-not-scaled': ('85', 'the planes not scaled to a normal of length 1', [
        (A, '    return row / glm::length(glm::vec3(row));', '    return row;')]),
    'a14-no-invalidate': ('112', 'the list read back without Invalidate', [
        (A, '    if (auto read = list_->Invalidate(); !read)\n        return read;\n', '')]),
    'a15-no-host-barrier': ('112', 'no barrier from the culling to the host', [
        (A, '    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, '
            'VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '')]),
    # App B, Telescope
    'b01-no-reset': ('81', 'the queries never reset', [
        (B, '    queries_->Reset(cb);\n', '')]),
    'b02-ended-before-draw': ('81', 'each query ended before its draw', [
        (B, '        queries_->Begin(cb, d);\n', '        queries_->Begin(cb, d);\n        queries_->End(cb, d);\n'),
        (B, '        queries_->End(cb, d);\n    }\n', '    }\n')]),
    'b03-one-query-for-both': ('81', 'one query around both passes', [
        (B, '        queries_->Begin(cb, d);\n', '        if (d == 0u)\n            queries_->Begin(cb, 0u);\n'),
        (B, '        queries_->End(cb, d);\n', '        if (d == 1u)\n            queries_->End(cb, 0u);\n')]),
    'b04-no-statistics-feature': ('81', 'the device made without pipelineStatisticsQuery', [
        (B, '\n                 .Require(&VkPhysicalDeviceFeatures::pipelineStatisticsQuery)', '')]),
    'b05-one-count-late': ('93', 'every range one count late: each starts after its own stars', [
        (BS, 'commands[m] = Command(vertices, counts[m], kFirstVertex[m], run);\n            cursor[m] = run;',
             'commands[m] = Command(vertices, counts[m], kFirstVertex[m], run + counts[m]);\n'
             '            cursor[m] = run + counts[m];')]),
    'b06-no-prefix-sum': ('93', 'no prefix sum: every range starts at slot 0', [
        (BS, 'commands[m] = Command(vertices, counts[m], kFirstVertex[m], run);\n            cursor[m] = run;',
             'commands[m] = Command(vertices, counts[m], kFirstVertex[m], 0u);\n            cursor[m] = 0u;')]),
    'b07-placed-at-own-number': ('93', 'each kept star placed at its own number, not the next slot of its range', [
        (BS, '        instances[atomicAdd(cursor[mesh], 1u)] = i;', '        instances[i] = i;')]),
    'b08-no-barrier-after-count': ('93', 'no barrier between the count and the prefix sum', [
        (BS, '            atomicAdd(counts[mesh], 1u);\n    }\n    barrier();\n', '            atomicAdd(counts[mesh], 1u);\n    }\n')]),
    'b09-every-star-kept': ('93', 'every star kept: the view\'s test left out of the generator', [
        (BS, '        kept = distance(s.centre, view.centre) <= view.radius + s.radius;', '        kept = true;')]),
    'b10-no-instances': ('112', 'the expected vertices without the instances: each command\'s vertices once', [
        (B, '        vertices += uint64_t(c.vertexCount) * c.instanceCount;', '        vertices += c.vertexCount;')]),
    'b11-triangles-as-vertices': ('112', 'the expected triangles as many as the vertices', [
        (B, '    expected_ = {vertices, vertices / 3u, vertices};', '    expected_ = {vertices, vertices, vertices};')]),
    'b12-shader-exactly': ('112', 'the vertex shader judged exactly, not at least', [
        (B, '                lamp = (k == 2u ? m >= e : m == e) ? kRight : kWrong;',
            '                lamp = m == e ? kRight : kWrong;')]),
    'b13-never-planted': ('112', 'the fault never planted: both passes the same', [
        (B, '        view.plant = d;', '        view.plant = 0u;')]),
    'b14-barrier-not-to-indirect': ('93', 'the barrier after the generator reaching the vertex shader only, not the indirect read', [
        (B, '                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,\n'
            '                              VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);',
            '                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,\n'
            '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT);')]),
    'b15-no-indirect-usage': ('93', 'the draws buffers made without indirect-buffer usage', [
        (B, 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,')]),
    'b16-no-barriers': ('93', 'no barrier() at all between the phases', [
        (BS, '        counts[i] = 0u;\n    barrier();\n', '        counts[i] = 0u;\n'),
        (BS, '            atomicAdd(counts[mesh], 1u);\n    }\n    barrier();\n', '            atomicAdd(counts[mesh], 1u);\n    }\n'),
        (BS, '        listSize = run;\n    }\n    barrier();\n', '        listSize = run;\n    }\n')]),
    'b17-no-atomics': ('93', 'the counts and the slots taken with plain adds, no atomicAdd', [
        (BS, '            atomicAdd(counts[mesh], 1u);', '            counts[mesh] += 1u;'),
        (BS, '        instances[atomicAdd(cursor[mesh], 1u)] = i;', '        instances[cursor[mesh]++] = i;')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    finals = {}
    for x in 'ab':
        d = Path(tempfile.mkdtemp()) / x
        subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
        finals[x] = d
    for name, (topic, words, edits) in VARIANTS.items():
        src = finals[name[0]] / 'Source'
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
