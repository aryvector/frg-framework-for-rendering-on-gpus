"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson95) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 95: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    Every file of the app, its four shaders among them, comes from the reference app (job D, 11 November: the learner
    writes the shaders, so the course no longer ships vis.vert and fullscreen.vert); README.md, expected.spec and
    floor.bin from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson95')
APP = W / 'apps' / 'lesson95'
CORR = '    w /= vec3(c[0].w, c[1].w, c[2].w);                          // corrected for perspective\n    w /= w.x + w.y + w.z;\n'
FWDV = '''#version 450
// A forward vertex shader: the floor through the camera, its world position passed on.
layout(location = 0) in vec3 inPos;
layout(location = 0) out vec3 world;
vec4 Project(vec3 p) { vec3 v = p - vec3(0.0, 0.6, 0.0); return vec4(v.x, -v.y, 0.5 * v.z, v.z); }
void main() { world = inPos; gl_Position = Project(inPos); }
'''
FWDF = '''#version 450
// A forward fragment shader: the checker at the interpolated world position.
layout(location = 0) in vec3 world;
layout(location = 0) out vec4 o;
vec2 FloorUV(vec3 p) { return vec2(p.x * 0.5 + 0.5, (p.z - 1.0) / 4.0); }
vec3 Checker(vec2 uv) { float c = mod(floor(uv.x * 8.0) + floor(uv.y * 8.0), 2.0); return mix(vec3(0.9, 0.85, 0.7), vec3(0.2, 0.3, 0.55), c); }
void main() { o = vec4(Checker(FloorUV(world)), 1.0); }
'''
EDGE = '''    // What only the ids know: where the pixel to the right shows another triangle (not the sky), an edge, in white.
    const ivec2 right = ivec2(gl_FragCoord.xy) + ivec2(1, 0);
    if (right.x < textureSize(visBuffer, 0).x) {             // inside the target: a fetch outside it is undefined
        const uint next = texelFetch(visBuffer, right, 0).r;
        if (next != 0u && next != id) o = vec4(1.0);
    }
'''
PICTURE = {'no hand-over between the passes'}   # stopped at stage 4: its picture checked too, with shadertool
HAND = """        FRG::Resources::TransitionImage(cb, ids.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);\n"""
V = [
    ('the reference app, unchanged', [], 1),
    ('the weights not corrected for perspective', [('shader.frag', CORR, '')], 1),
    ('the first pass without the + 1', [('vis.frag', 'uint(gl_PrimitiveID) + 1u', 'uint(gl_PrimitiveID)')], 1),
    ('without the + 1, and the rebuild taking nothing off', [('vis.frag', 'uint(gl_PrimitiveID) + 1u', 'uint(gl_PrimitiveID)'),
                                                            ('shader.frag', 'const uint tri = id - 1u;', 'const uint tri = id;')], 1),
    ('the rebuild taking nothing off', [('shader.frag', 'const uint tri = id - 1u;', 'const uint tri = id;')], 1),
    ('the resolve pipeline with the default cull mode', [('main.cpp', '.SetCullMode(FRG::Pipelines::CullMode::None).AddDescriptorSetLayout(layout)',
                                                          '.AddDescriptorSetLayout(layout)')], 1),
    ('the id read through the sampler', [('shader.frag', 'texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r', 'texture(visBuffer, gl_FragCoord.xy / vec2(160.0, 120.0)).r')], 1),
    ('the device without the geometryShader feature', [('main.cpp', '    core.features.geometryShader = VK_TRUE;\n', '')], 1),
    ('no hand-over between the passes', [('main.cpp', HAND, '')], 1),
    ('the id target without SAMPLED', [('main.cpp', 'const std::vector<FRG::FrameGraph::TargetUse> uses = {FRG::FrameGraph::TargetUse::ColourWrite, FRG::FrameGraph::TargetUse::Sampled};',
                                        'const std::vector<FRG::FrameGraph::TargetUse> uses = {FRG::FrameGraph::TargetUse::ColourWrite};')], 1),
    # added 11 November (job D): the learner now writes vis.vert and fullscreen.vert, and every rule of Steps 7 to 10 is measured
    ('the first pass\'s camera 0.5 above the floor, the rebuild\'s 0.6', [('vis.vert', 'vec3 v = p - vec3(0.0, 0.6, 0.0);', 'vec3 v = p - vec3(0.0, 0.5, 0.0);')], 1),
    ('the full-screen triangle at (-1, -1), (1, -1), (-1, 1): half the screen', [('fullscreen.vert', 'gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);', 'gl_Position = vec4(p - 1.0, 0.0, 1.0);')], 1),
    ('the id sampler left as the builder makes it: linear', [('main.cpp', 'FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Nearest).SetMipmapMode(FRG::Resources::MipmapMode::Nearest).Build(device)',
                                                             'FRG::Resources::SamplerBuilder().Build(device)')], 1),
    ('the resolve pipeline without the set layout', [('main.cpp', '.SetCullMode(FRG::Pipelines::CullMode::None).AddDescriptorSetLayout(layout)', '.SetCullMode(FRG::Pipelines::CullMode::None)')], 1),
    ('everything shaded in the first pass: shader.frag a forward fragment shader', [('shader.frag', '*', """#version 450
// A forward fragment shader: the floor coordinate interpolated by the rasterizer, the checker there, in one pass.
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;
vec3 Checker(vec2 uv) {
    float c = mod(floor(uv.x * 8.0) + floor(uv.y * 8.0), 2.0);
    return mix(vec3(0.9, 0.85, 0.7), vec3(0.2, 0.3, 0.55), c);
}
void main() { o = vec4(Checker(uv), 1.0); }
""")], 1),
    ('the visibility pipeline with the default cull mode', [('main.cpp', '.AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0).SetCullMode(FRG::Pipelines::CullMode::None)',
                                                             '.AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0)')], 1),
    # added in the fix round, 11 November: the rebuild marks the ids' edges (the check at (48, 84)); the forward app
    ('the frame drawn forward in one pass, shader.frag and the first pass unused but in the folder', [
        ('fwd.vert', '+', FWDV), ('fwd.frag', '+', FWDF),
        ('main.cpp', 'AddShader(folder / "fullscreen.vert").AddShader(folder / "shader.frag")\n                            .SetCullMode(FRG::Pipelines::CullMode::None).AddDescriptorSetLayout(layout)',
                     'AddShader(folder / "fwd.vert").AddShader(folder / "fwd.frag")\n                            .AddVertexBinding(0, 12).AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0).SetCullMode(FRG::Pipelines::CullMode::None)'),
        ('main.cpp', 'fa.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;', 'fa.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; fa.clearValue.color.float32[3] = 1.0f;'),
        ('main.cpp', '        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve.Layout(), 0, 1, &set, 0, nullptr);\n        vkCmdDraw(cb, 3, 1, 0, 0);\n',
                     '        vkCmdBindVertexBuffers(cb, 0, 1, &vb, &zero);\n        vkCmdBindIndexBuffer(cb, indexBuffer.Handle(), 0, VK_INDEX_TYPE_UINT32);\n        vkCmdDrawIndexed(cb, uint32_t(indices.size()), 1, 0, 0, 0);\n')], 1),
    ('the rebuild without its edges', [('shader.frag', EDGE, '')], 1),
    ('the id read with textureLod', [('shader.frag', 'texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r', 'textureLod(visBuffer, gl_FragCoord.xy / vec2(160.0, 120.0), 0.0).r')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'floor.bin'):
        shutil.copy(C / 'apps' / 'lesson95' / g, APP / g)
    for g in ('main.cpp', 'vis.vert', 'vis.frag', 'fullscreen.vert', 'shader.frag'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g and a == '*': t = b   # the whole file replaced
            elif f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for f, a, b in pairs:
        if a == '+': (APP / f).write_text(b)   # a file the reference app does not have
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '95'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
        if name in PICTURE and (APP / 'build' / 'out.png').exists():   # the picture it wrote, checked as stage 5 would
            c = subprocess.run(['./shadertool.sh', '--check-image', str(APP / 'build' / 'out.png'), '--spec', str(APP / 'expected.spec')],
                               cwd=W, capture_output=True, text=True)
            print('  its picture, checked as stage 5 checks it: ' + ' '.join(l.strip() for l in c.stdout.splitlines() if 'passing' in l))
