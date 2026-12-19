"""Lesson 02's measured claims outside the checks.

What it measures:
1. Step 2: glslang refuses ray tracing and ray queries at #version 450, and accepts a mesh shader at 450.
2. Step 5: the subgroup size lavapipe reports, at this CPU's vector width and at 128 bits (LP_NATIVE_VECTOR_WIDTH).
3. lesson02.spec's no-branch hint: which of a ternary and clamp compile to OpBranchConditional.
4. (style 4) every GLSL block on the page, taken from lesson.md and rendered at 256 by 256 with shadertool.bat, with the
   pixels the page names; Step 4's swizzles; Step 10's divisions (int / int, float / int, a plain 255); the answer is
   turn/fade.frag.
5. Step 2's "Every shader in the early lessons starts with this line": the first line of every fragment and vertex
   shader in Lessons 02 to 20's shaders/ and turn/ folders, counted.

How to run it (it works in a temporary folder of its own, so no shadertool output lands in the course folder):
    python3 claims.py [COURSE] > claims.out          COURSE defaults to course

The machine: Windows 11, the Vulkan SDK 1.4.357 (glslangValidator, spirv-dis, vulkaninfoSDK), Mesa 25.2.8's lavapipe,
llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318. shadertool.bat runs as the learner runs it, through cmd, with Git's
Unix tools off PATH (wintools.bat_env)."""
import os, re, shutil, subprocess, sys, tempfile, warnings
from collections import Counter
from pathlib import Path
from frgpaths import COURSE_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
warnings.simplefilter('ignore', DeprecationWarning)
from PIL import Image
from wintools import bat_env

L = Path(__file__).resolve().parents[1]
C = Path(sys.argv[1] if len(sys.argv) > 1 else COURSE_DIR).resolve()
SDK = Path(os.environ['VK_SDK_PATH']) / 'Bin'
ENV = bat_env({'FRG_NO_RECORD': '1'})
D = Path(tempfile.mkdtemp())
os.chdir(D)


def run(*args, env=None):
    return subprocess.run([str(a) for a in args], capture_output=True, text=True, env=env)


# 1. ray tracing, ray queries and mesh shaders at 450 and 460
print(run(SDK / 'glslangValidator', '--version').stdout.splitlines()[0])
for v in (450, 460):
    src = {
        f'rt{v}.rgen': f'#version {v}\n#extension GL_EXT_ray_tracing : require\nlayout(location=0) rayPayloadEXT vec3 p;\n'
                       'layout(set=0,binding=0) uniform accelerationStructureEXT tlas;\n'
                       'void main(){ traceRayEXT(tlas,0,0xff,0,0,0,vec3(0),0.0,vec3(0,0,1),1.0,0); }\n',
        f'rq{v}.frag': f'#version {v}\n#extension GL_EXT_ray_query : require\n'
                       'layout(set=0,binding=0) uniform accelerationStructureEXT tlas;\nlayout(location=0) out vec4 o;\n'
                       'void main(){ rayQueryEXT q; rayQueryInitializeEXT(q,tlas,0,0xff,vec3(0),0.0,vec3(0,0,1),1.0); '
                       'rayQueryProceedEXT(q); o=vec4(1); }\n',
        f'ms{v}.mesh': f'#version {v}\n#extension GL_EXT_mesh_shader : require\nlayout(local_size_x=1) in;\n'
                       'layout(triangles,max_vertices=3,max_primitives=1) out;\n'
                       'void main(){ SetMeshOutputsEXT(3,1); for(int i=0;i<3;i++) gl_MeshVerticesEXT[i].gl_Position=vec4(0); '
                       'gl_PrimitiveTriangleIndicesEXT[0]=uvec3(0,1,2); }\n'}
    for f, text in src.items():
        Path(f).write_text(text)
        r = run(SDK / 'glslangValidator', '-V', '--target-env', 'vulkan1.3', f, '-o', 'out.spv')
        err = next((l for l in (r.stdout + r.stderr).splitlines() if 'ERROR' in l), '')
        print(f'{f}: exit {r.returncode}  {err}')
print()

# 2. the subgroup size, at this CPU's vector width and at 128 bits
for extra in ({}, {'LP_NATIVE_VECTOR_WIDTH': '128'}):
    out = run(SDK / 'vulkaninfoSDK', env={**os.environ, **extra}).stdout.splitlines()
    print('\n'.join([l.rstrip() for l in out if re.search(r'deviceName|^\s*subgroupSize ', l)][:2]))
print()

# 3. which of a ternary and clamp compile to a branch
H = '#version 450\nlayout(location=0) out vec4 o;\nvoid main(){ float x=gl_FragCoord.x/256.0; '
for name, body in [('ternary_values', 'float a = x>0.5 ? 1.0 : 0.0; o=vec4(a); }\n'),
                   ('ternary_calls', 'float a = x>0.5 ? sin(x) : cos(x); o=vec4(a); }\n'),
                   ('clamp', 'o=vec4(clamp(x*2.0,0.0,1.0)); }\n')]:
    Path(name + '.frag').write_text(H + body)
    run(SDK / 'glslangValidator', '-V', name + '.frag', '-o', name + '.spv')
    dis = run(SDK / 'spirv-dis', name + '.spv').stdout
    print(f'{name}: OpBranchConditional {dis.count("OpBranchConditional")}, OpSelect {dis.count("OpSelect")}')
print()


# 4. every GLSL block on the page, and the pixels the page names
def render(src, name):
    f = D / (name + '.frag'); f.write_text(src)
    png = D / (name + '.png')
    subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--headless', '--size', '256', '256',
                    '--out', str(png)], capture_output=True, text=True, env=ENV, cwd=D)
    return Image.open(png).convert('RGBA').load()


md = (L / 'lesson.md').read_text(encoding='utf-8').split('\n')
blocks, i = [], 0
while i < len(md):
    if md[i].startswith('```'):
        j = i + 1
        while not md[j].startswith('```'): j += 1
        if md[i + 1].startswith('#version'): blocks.append((i + 2, '\n'.join(md[i + 1:j]) + '\n'))
        i = j
    i += 1
print(f'GLSL blocks on the page: {len(blocks)}')
for line, src in blocks:
    px = render(src, f'block{line}')
    print(f'  block at line {line}: (0, 128) {px[0, 128]}  (128, 128) {px[128, 128]}  (255, 128) {px[255, 128]}  (4, 4) {px[4, 4]}  (64, 32) {px[64, 32]}')
fade = (L / 'turn' / 'fade.frag').read_text()
print('  the answer block is turn/fade.frag:', any(src == fade for _, src in blocks))
H = '#version 450\nlayout(location = 0) out vec4 out_color;\nvoid main()\n{\n    vec4 c = vec4(1.0, 0.5, 0.0, 1.0);\n'
for name, body in [('swizzle c.bgr', 'out_color = vec4(c.bgr, 1.0);'), ('swizzle c.xy', 'out_color = vec4(c.xy, 0.0, 1.0);'),
                   ('green 128 / 255', 'out_color = vec4(1.0, 128 / 255, 0.0, 1.0);'),
                   ('green 128.0 / 255', 'out_color = vec4(1.0, 128.0 / 255, 0.0, 1.0);'),
                   ('a plain 255', 'out_color = vec4(255.0, 128.0, 0.0, 255.0) / 255;')]:
    px = render(H + '    ' + body + '\n}\n', name.replace(' ', '_').replace('/', 'over').replace('.', 'p'))
    print(f'  {name}: (128, 128) {px[128, 128]}')
# Step 8: blending is off (half alpha leaves red, green and blue as written); Step 2: an output at a location nothing is
# drawn into goes nowhere (the picture keeps what it was cleared to).
px = render(H + '    out_color = vec4(1.0, 0.5, 0.0, 0.5);\n}\n', 'half_alpha')
print(f'  alpha 0.5: (128, 128) {px[128, 128]}')
px = render('#version 450\nlayout(location = 1) out vec4 other;\nvoid main()\n{\n    other = vec4(1.0, 0.0, 0.0, 1.0);\n}\n', 'location1')
print(f'  red written at location 1: (128, 128) {px[128, 128]}  (4, 4) {px[4, 4]}')
# Step 9: clamping both ways (below 0 becomes 0, above 1 becomes 1).
px = render(H + '    out_color = vec4(-1.0, 2.0, 0.5, 1.0);\n}\n', 'clamped')
print(f'  vec4(-1.0, 2.0, 0.5, 1.0): (128, 128) {px[128, 128]}')
# Step 4: a * 2.0 doubles each number; dot multiplies part by part and adds (1*4 + 2*5 + 3*6 = 32, shown as 0.32).
px = render(H + '    vec3 a = vec3(0.1, 0.2, 0.3);\n    out_color = vec4(a * 2.0, 1.0);\n}\n', 'times2')
print(f'  vec3(0.1, 0.2, 0.3) * 2.0: (128, 128) {px[128, 128]}  (expected (51, 102, 153))')
px = render(H + '    out_color = vec4(dot(vec3(1.0, 2.0, 3.0), vec3(4.0, 5.0, 6.0)) / 100.0, 0.0, 0.0, 1.0);\n}\n', 'dot')
print(f'  dot(vec3(1, 2, 3), vec3(4, 5, 6)) / 100: (128, 128) {px[128, 128]}  (expected red 82, 0.32 of 255)')
# Step 12's answer: "a pixel's red is its column number, and its green half of that, rounded", at every pixel.
px = render(fade, 'fade_all')
bad_r = sum(1 for x in range(256) for y in range(256) if px[x, y][0] != x)
bad_g = sum(1 for x in range(256) for y in range(256) if abs(px[x, y][1] - x / 2) > 0.5)
other = sum(1 for x in range(256) for y in range(256) if px[x, y][2] != 0 or px[x, y][3] != 255)
print(f'  the answer, all 65536 pixels: red not the column {bad_r}, green more than 0.5 from column / 2 {bad_g}, blue not 0 or alpha not 255 {other}')
print()

# 5. the first line of every fragment and vertex shader in Lessons 02 to 20's shaders/ and turn/ folders
first = Counter()
for n in range(2, 21):
    for sub in ('shaders', 'turn'):
        for f in sorted((L.parent / f'{n:02d}' / sub).glob('*.frag')) + sorted((L.parent / f'{n:02d}' / sub).glob('*.vert')):
            first[f.read_text().split('\n')[0]] += 1
for line, n in sorted(first.items()):
    print(f'{n:7d} {line}')
os.chdir(L); shutil.rmtree(D)
