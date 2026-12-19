#!/usr/bin/env python3
"""Lesson 154's mistakes, one a patch: each is the finished reference app (../answer, unmarked) with ONE change, written
to variants/NAME.patch with two header lines (Mistake, Topic) that appvariants.py prints. python make_variants.py
(BASE=folder: take the working copies BASE/154a and BASE/154b in place of the answers; ONLYAPP=a or b: one app)."""
import difflib, os, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
C, GF = 'Source/Courtyard.cpp', 'Source/Shaders/gbuffer.frag'
T, TK, M, R, LF = 'Source/Thrifty.cpp', 'Source/Shaders/gbuffer.task', 'Source/Shaders/gbuffer.mesh', 'Source/Shaders/rates.comp', 'Source/Shaders/light.frag'
D, B, F, K = 'Source/Shaders/direct.comp', 'Source/Shaders/bounce.comp', 'Source/Shaders/filter.comp', 'Source/Shaders/compose.comp'
# bounce.comp's two functions that ask ray queries, whole: run a24 takes them out.
SEES_SUN = '''bool SeesSun(vec3 p, vec3 n)
{
    rayQueryEXT q;
    rayQueryInitializeEXT(q, courtyard, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF,
                          OffsetRayOrigin(p, n), 0.0, scene.toSun.xyz, 100.0);
    while (rayQueryProceedEXT(q)) {}
    return rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT;
}
'''
INCOMING = '''// The light that comes back along one ray from p: the sky's, or the sunlit surface's it meets.
vec3 Incoming(vec3 p, vec3 n, vec3 d)
{
    const vec3 o = OffsetRayOrigin(p, n);
    rayQueryEXT q;
    rayQueryInitializeEXT(q, courtyard, gl_RayFlagsOpaqueEXT, 0xFF, o, 0.0, d, 100.0);
    while (rayQueryProceedEXT(q)) {}
    if (rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionNoneEXT)
        return kSky;
    const vec4 record = triangle[rayQueryGetIntersectionPrimitiveIndexEXT(q, true)];
    const vec3 hit    = o + d * rayQueryGetIntersectionTEXT(q, true);
    vec3       nHit   = record.xyz;
    if (dot(nHit, d) > 0.0)
        nHit = -nHit;   // the back of a wall: the side the ray came from
    const float sun = max(dot(nHit, scene.toSun.xyz), 0.0);
    if (sun <= 0.0 || !SeesSun(hit, nHit))
        return vec3(0.0);
    return kAlbedo[int(record.w + 0.5)] * kSun * sun;
}
'''

V = [  # name, mistake, topic, [(file, old, new, count)]
 # App A
 ('a01-no-depth-test', 'the G-buffer drawn without the depth test', 'Lesson 154',
  [(C, '.SetDepthTest(true, VK_COMPARE_OP_LESS)\n                        .SetDepthWrite(true)', '.SetDepthTest(false)', 1)]),
 ('a02-no-shadow-ray', 'no shadow ray: the sun seen from every point that faces it', 'Lesson 154',
  [(D, 'if (sun > 0.0 && !SeesSun(p.xyz, n))', 'if (false)', 1)]),
 ('a03-origin-not-offset', 'the shadow ray from the point itself, not OffsetRayOrigin', 'Lesson 129',
  [(D, 'OffsetRayOrigin(p, n), 0.0, scene.toSun.xyz', 'p, 0.0, scene.toSun.xyz', 1)]),
 ('a04-hit-albedo-ignored', 'a bounce ray brings back the sunlight on what it hit, not times its albedo', 'Lesson 154',
  [(B, 'return kAlbedo[int(record.w + 0.5)] * kSun * sun;', 'return kSun * sun;', 1)]),
 ('a05-same-numbers', 'the same random numbers in every pixel', 'Lesson 139',
  [(B, 'PixelRng(uint(pixel.x), uint(pixel.y), scene.view, scene.frame)', 'PixelRng(0u, 0u, scene.view, scene.frame)', 1)]),
 ('a06-hit-shadow-not-tested', 'the sun counted at a bounce ray\'s hit without its shadow ray', 'Lesson 154',
  [(B, 'if (sun <= 0.0 || !SeesSun(hit, nHit))', 'if (sun <= 0.0)', 1)]),
 ('a08-custom-index', 'the hit\'s record found by the instance\'s custom index, not the triangle\'s number', 'Lesson 154',
  [(B, 'triangle[rayQueryGetIntersectionPrimitiveIndexEXT(q, true)]', 'triangle[rayQueryGetIntersectionInstanceCustomIndexEXT(q, true)]', 1)]),
 ('a09-not-divided', 'the filter\'s sum not divided by the weights', 'Lesson 151',
  [(F, 'imageStore(destination, pixel, vec4(sum / weights, 1.0))', 'imageStore(destination, pixel, vec4(sum, 1.0))', 1)]),
 ('a10-gap-one', 'every filter pass with taps 1 apart', 'Lesson 151',
  [(C, 'const FilterPass pass{i, 1u << i};', 'const FilterPass pass{i, 1u};', 1)]),
 ('a11-no-normal-weight', 'the filter without its normal weight', 'Lesson 151',
  [(F, ' *\n                            NormalWeight(nP, imageLoad(normal, q).xyz);', ';', 1)]),
 ('a12-no-depth-weight', 'the filter without its depth weight', 'Lesson 151',
  [(F, '                            DepthWeight(zP, zQ, gradient, length(vec2(dx, dy)) * float(pass.gap)) *\n', '', 1)]),
 ('a13-view-unfiltered', 'the view lit by the bounce as traced, not filtered', 'Lesson 154',
  [(K, 'kSun * imageLoad(direct, at).r + Filtered(at)', 'kSun * imageLoad(direct, at).r + imageLoad(bounce, at).rgb', 1)]),
 ('a14-view-no-bounce', 'the view lit by the sun alone: the bounce not added', 'Lesson 154',
  [(K, 'kSun * imageLoad(direct, at).r + Filtered(at)', 'kSun * imageLoad(direct, at).r', 1)]),
 ('a15-result-sampled', 'the compose\'s use of the filtered result given as a sampled texture', 'Lesson 66',
  [(C, '{result, Usage::StorageRead}, {Picture', '{result, Usage::SampledTexture}, {Picture', 1)]),
 ('a16-no-barrier-between', 'the graph records the first use\'s transition, and no barrier between passes', 'Lesson 66',
  [(C, '            b = *needed;', '            continue;', 1)]),
 ('a17-barrier-when-none', 'the graph records a barrier where BarrierFor says none is needed', 'Lesson 66',
  [(C, '''            if (!needed)
                continue;   // a read after a read in the same layout: nothing to wait for
            b = *needed;''', '''            b = needed ? *needed : FrameGraph::Barrier{after.stage, 0u, after.stage, after.access, after.layout, after.layout};''', 1)]),
 ('a18-last-use-forgotten', 'the graph forgets each image\'s last use: every use from UNDEFINED', 'Lesson 66',
  [(C, '        if (last_[use.slot])', '        if (false)', 1)]),
 ('a19-end-before-begin', 'the G-buffer\'s region ended before it begins', 'Lesson 80',
  [(C, '    timer_->Begin(cb, 0u);\n', '    timer_->End(cb, 0u);\n    timer_->Begin(cb, 0u);\n', 1),
   (C, '    vkCmdEndRendering(cb);\n    timer_->End(cb, 0u);\n', '    vkCmdEndRendering(cb);\n', 1)]),
 ('a20-never-ended', 'the filter\'s region never ended', 'Lesson 80',
  [(C, '    timer_->End(cb, 3u);\n', '', 1)]),
 ('a21-no-reset', 'the timer\'s queries never reset', 'Lesson 80',
  [(C, '    timer_->Reset(cb);\n', '', 1)]),
 ('a22-floor-albedo-everywhere', 'the G-buffer writes the floor\'s albedo for every surface', 'Lesson 154',
  [(GF, 'albedo   = vec4(kAlbedo[vSurface], 1.0);', 'albedo   = vec4(kAlbedo[0], 1.0);', 1)]),
 ('a23-one-count-a-pass', 'the graph counts one barrier a pass, however many images the pass changes', 'Lesson 66',
  [(C, '    barriers_ += static_cast<uint32_t>(barriers.size());', '    barriers_ += 1u;', 1)]),
 ('a24-no-ray-traced', 'the bounce taken as the sky\'s light: no ray query in bounce.comp', 'Lesson 154',
  [(B, 'sum += Incoming(p.xyz, n, CosineAround(n, rng));', 'sum += kSky;', 1),
   (B, SEES_SUN, '', 1), (B, INCOMING, '', 1)]),
 # App B
 ('b01-second-triangle', 'the mesh shader\'s second triangle of each quad (b, c, d), not (a, c, d)', 'Lesson 90',
  [(M, 'uvec3(a, c, d)', 'uvec3(b, c, d)', 1)]),
 ('b02-half-the-triangles', 'the mesh shader declares half its triangles: one a quad', 'Lesson 90',
  [(M, 'SetMeshOutputsEXT(vertices, 2u * quads);', 'SetMeshOutputsEXT(vertices, quads);', 1)]),
 ('b03-middle-alone', 'the task shader tests the patch\'s middle alone, not its sphere', 'Lesson 90',
  [(TK, '< -bound.w)', '< 0.0)', 1)]),
 ('b04-whether-not-how-many', 'the check asks whether a patch is in the list, not how many times', 'Lesson 112',
  [(T, 'if (times[k] >= 2u)', 'if (false)', 1)]),
 ('b05-count-not-reset', 'the list\'s count never set back to 0', 'Lesson 112',
  [(T, '    vkCmdFillBuffer(cb, list_->Handle(), 0u, sizeof(uint32_t), 0u);\n', '', 1)]),
 ('b06-no-fill-barrier', 'no barrier between setting the count to 0 and the task shader', 'Lesson 112',
  [(T, '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '', 1)]),
 ('b07-no-edge-test', 'the rates without the edge test: one surface or many, by distance alone', 'Lesson 102',
  [(R, 'if (mixed || nearest < kNear)', 'if (nearest < kNear)', 1)]),
 ('b08-width-height-swapped', 'the emulation reads the width from the code\'s low bits and the height from bits 2 and 3', 'Lesson 102',
  [(LF, 'vec2(float(1u << ((code >> 2) & 3u)), float(1u << (code & 3u)))', 'vec2(float(1u << (code & 3u)), float(1u << ((code >> 2) & 3u)))', 1)]),
 ('b09-every-pixel', 'the emulation shades every pixel at its own centre, whatever the rate', 'Lesson 102',
  [(LF, 'return (floor(gl_FragCoord.xy / size) + 0.5) * size;', 'return gl_FragCoord.xy;', 1)]),
 ('b10-area-corner', 'the emulation shades at the fragment area\'s corner, not its centre', 'Lesson 102',
  [(LF, 'return (floor(gl_FragCoord.xy / size) + 0.5) * size;', 'return floor(gl_FragCoord.xy / size) * size;', 1)]),
 ('b11-no-shadow-ray', 'the light without its shadow ray', 'Lesson 154',
  [(LF, 'if (sun > 0.0 && !SeesSun(p.xyz, n))', 'if (false)', 1)]),
 ('b12-no-compute-to-light', 'no barrier between the compute passes and the light\'s fragment shader', 'Lesson 154',
  [(T, '''    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
''', '', 1)]),
 ('b13-no-launch', 'the task shader never calls EmitMeshTasksEXT', 'Lesson 90',
  [(TK, '    EmitMeshTasksEXT(kept, 1u, 1u);\n', '', 1)]),
 ('b14-slots-by-hand', 'each slot taken by reading the count and adding to it by hand, not atomicAdd', 'Lesson 90',
  [(TK, 'payload.ids[atomicAdd(kept, 1u)] = p;', 'payload.ids[kept++] = p;', 1),
   (TK, 'const uint slot = atomicAdd(list.count, 1u);', 'const uint slot = list.count++;', 1)]),
 ('b15-nothing-culled', 'the task shader keeps every patch: no test against the planes', 'Lesson 90',
  [(TK, 'bool keep = !Outside(patches[p].bound);', 'bool keep = true;', 1)]),
 ('b16-missing-not-asked', 'the check never asks whether a patch the reference keeps is missing from the list', 'Lesson 112',
  [(T, 'else if (reference == Kept && times[k] == 0u)', 'else if (false)', 1)]),
 ('b17-faults-not-declared', 'the option --faults never declared in the constructor', 'Lesson 37',
  [(T, '''    AddChoiceOption<Faults>("faults", "The culling's faults, made on purpose for the check to find",
                            {{"none", Faults::None}, {"planted", Faults::Planted}}, faults_, "none");
''', '', 1)]),
]
if os.environ.get('ONLYAPP'):
    V = [v for v in V if v[0][0] == os.environ['ONLYAPP']]

def unmarked(app):
    if os.environ.get('BASE'):   # a folder of working copies, 154a and 154b, in place of the answers
        return Path(os.environ['BASE']) / f'154{app}'
    d = Path(tempfile.mkdtemp())
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', str(HERE.parent / 'answer' / app), str(d)],
                   check=True, capture_output=True)
    return d

(HERE / 'variants').mkdir(exist_ok=True)
bases = {}
for name, mistake, topic, edits in V:
    app = name[0]
    base = bases.setdefault(app, unmarked(app))
    texts = {}
    for f, old, new, count in edits:
        t = texts.get(f, (base / f).read_text())
        assert t.count(old) == count, (name, f, old, t.count(old))
        texts[f] = t.replace(old, new)
    out = [f'Mistake: {mistake}\n', f'Topic: {topic}\n']
    for f, t in texts.items():
        out += difflib.unified_diff((base / f).read_text().splitlines(True), t.splitlines(True), 'a/' + f, 'b/' + f)
    (HERE / 'variants' / f'{name}.patch').write_text(''.join(out))
print(len(V), 'patches')
