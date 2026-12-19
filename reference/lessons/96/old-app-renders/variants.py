"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson96) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 96: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    Every file of the app, its four shaders among them, comes from the reference app (job D, 11 November: the learner
    writes the shaders, so the course no longer ships vis.vert, vis.frag and fullscreen.vert); README.md, expected.spec,
    tiles.bin and checker.png from the course.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson96')
APP = W / 'apps' / 'lesson96'
G = '  o = textureGrad(tex, here, ddx, ddy);'
FWDV = '''#version 450
// A forward vertex shader: the tiles through the camera, each corner's texture coordinate passed on.
layout(location = 0) in vec3 inPos;
layout(location = 0) out vec2 uv;
vec4 Project(vec3 p) {
    vec3 v = p - vec3(0.0, 1.2, 0.0);
    const float s = 0.4327, c = 0.9015;
    float y = c * v.y + s * v.z, z = -s * v.y + c * v.z;
    return vec4(v.x, -y, 0.5 * z, z);
}
void main() { uint k = uint(gl_VertexIndex) % 4u; uv = vec2(float(k & 1u), float(k >> 1u)); gl_Position = Project(inPos); }
'''
FWDF = '''#version 450
// A forward fragment shader: the checker sampled with the hardware's rates, which drawn forward are the triangle's own.
layout(location = 0) in vec2 uv;
layout(set = 0, binding = 3) uniform sampler2D tex;
layout(location = 0) out vec4 o;
void main() { o = texture(tex, uv); }
'''
EDGE = '''  // What only the ids know, as in Lesson 95: where the pixel to the right shows another triangle (not the sky), white.
  const ivec2 right = ivec2(gl_FragCoord.xy) + ivec2(1, 0);
  if (right.x < textureSize(visBuffer, 0).x) {           // inside the target: a fetch outside it is undefined
    const uint next = texelFetch(visBuffer, right, 0).r;
    if (next != 0u && next != id) o = vec4(1.0);
  }
'''
B = """            LevelBarrier(cb, texture.Handle(), level - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
"""
LAST = """        LevelBarrier(cb, texture.Handle(), levels - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                     VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
"""
V = [
    ('the reference app, unchanged', [], 1),
    ('texture: the hardware\'s rates of change', [('shader.frag', G, '  o = texture(tex, here);')], 1),
    ('textureLod at level 0', [('shader.frag', G, '  o = textureLod(tex, here, 0.0);')], 1),
    ('textureGrad, the vertical rate left out', [('shader.frag', G, '  o = textureGrad(tex, here, ddx, vec2(0.0));')], 1),
    ('textureGrad, the horizontal rate left out', [('shader.frag', G, '  o = textureGrad(tex, here, vec2(0.0), ddy);')], 1),
    ('textureGrad with the hardware\'s rates, dFdx and dFdy', [('shader.frag', G, '  o = textureGrad(tex, here, dFdx(here), dFdy(here));')], 1),
    # added 11 November (job D): the learner now writes vis.vert, vis.frag and fullscreen.vert, and every rule of Steps 7 to 9 is measured
    ('vis.vert with Lesson 95\'s camera', [('vis.vert', "    vec3 v = p - vec3(0.0, 1.2, 0.0);\n    const float s = 0.4327, c = 0.9015;  // sin and cos of the pitch, about 25.6 degrees\n    float y = c * v.y + s * v.z, z = -s * v.y + c * v.z;\n    return vec4(v.x, -y, 0.5 * z, z);\n", "    vec3 v = p - vec3(0.0, 0.6, 0.0);\n    return vec4(v.x, -v.y, 0.5 * v.z, v.z);\n")], 1),
    ('no barrier before each blit: level k - 1 still TRANSFER_DST_OPTIMAL', [('main.cpp', B, '')], 1),
    ('the blits VK_FILTER_NEAREST', [('main.cpp', 'VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);', 'VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_NEAREST);')], 1),
    ('the checker sampled ClampToEdge, not Repeat', [('main.cpp', '.SetAddressMode(FRG::Resources::AddressMode::Repeat)', '.SetAddressMode(FRG::Resources::AddressMode::ClampToEdge)')], 1),
    ('one barrier at the end, every level from TRANSFER_SRC_OPTIMAL', [('main.cpp', LAST, ''), ('main.cpp', 'LevelBarrier(cb, texture.Handle(), 0, levels - 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL', 'LevelBarrier(cb, texture.Handle(), 0, levels, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL')], 1),
    ('CornerUV with u and v the other way round', [('shader.frag', 'return vec2(float(c & 1u), float(c >> 1u));', 'return vec2(float(c >> 1u), float(c & 1u));')], 1),
    ('CornerUV of the corner\'s place in the triangle, not of its vertex index', [('shader.frag', 'uv[k] = CornerUV(vi);', 'uv[k] = CornerUV(uint(k));')], 1),
    # added in the fix round, 11 November: the narrow tile, the blue cell and the ids' edges are in the data and the spec
    ('the frame drawn forward in one pass, texture() with the hardware\'s rates; shader.frag unused but in the folder', [
        ('fwd.vert', '+', FWDV), ('fwd.frag', '+', FWDF),
        ('main.cpp', 'AddShader(folder / "fullscreen.vert").AddShader(folder / "shader.frag").SetCullMode(FRG::Pipelines::CullMode::None)',
                     'AddShader(folder / "fwd.vert").AddShader(folder / "fwd.frag").AddVertexBinding(0, 12).AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0).SetCullMode(FRG::Pipelines::CullMode::None)'),
        ('main.cpp', 'fa.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;', 'fa.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; fa.clearValue.color.float32[3] = 1.0f;'),
        ('main.cpp', '        vkCmdDraw(cb, 3, 1, 0, 0);\n        vkCmdEndRendering(cb);\n        FRG::Resources::TransitionImage(cb, frame.Handle()',
                     '        vkCmdBindVertexBuffers(cb, 0, 1, &vb, &zero); vkCmdBindIndexBuffer(cb, indexBuffer.Handle(), 0, VK_INDEX_TYPE_UINT32);\n        vkCmdDrawIndexed(cb, uint32_t(indices.size()), 1, 0, 0, 0);\n        vkCmdEndRendering(cb);\n        FRG::Resources::TransitionImage(cb, frame.Handle()')], 1),
    ('the resolve without its edges', [('shader.frag', EDGE, '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'tiles.bin', 'checker.png'):
        shutil.copy(C / 'apps' / 'lesson96' / g, APP / g)
    for g in ('main.cpp', 'vis.vert', 'vis.frag', 'fullscreen.vert', 'shader.frag'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for f, a, b in pairs:
        if a == '+': (APP / f).write_text(b)   # a file the reference app does not have
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '96'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
