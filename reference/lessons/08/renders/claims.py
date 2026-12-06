"""Lesson 08's measured claims that make.py and turn/variants.py do not print.
    python claims.py COURSE > claims.out
  1. Step 3's box: a fragment shader that reads gl_PrimitiveID compiles with OpCapability Geometry; one that does not,
     without it.
  2. Steps 3 and 9: which triangles show at time 1.9635, and which triangle each check pixel is in (cube and ball).
  3. Step 8: 0.4 * an int compiles in GLSL 4.50 and is refused in OpenGL ES's GLSL (#version 310 es, and 300 es, WebGL 2's).
  4. Step 9: a palette with green and blue swapped still passes all six checks.
  5. Step 4: shadertool's rasteriser settings (culling, front face, depth test), from its source.
  6. The page's commands as typed (Steps 4, 6, 9 and 10), from a folder laid out as the course's (the answer as
     yours.frag, turn/ball.frag as ball.frag, a copy of shader-specs), shadertool.bat run from the course. The window
     command is not run: it opens a window and waits.
  7. Steps 2, 3 and 10: the camera, the indexed draw of a mesh, the cube's faces and the sphere's mesh, from
     shadertool's source.
  8. Step 10's answer: the two ?: variants' compiled branches (OpSelect against OpBranchConditional).
  9. Step 4: every pixel of both face pictures, by colour.
 10. Step 3: this GPU's geometryShader and tessellationShader, and the specification's rule for PrimitiveId
     (validusage.json and vk.xml of the Vulkan SDK 1.4.357).
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357, glslangValidator, spirv-dis, vulkaninfoSDK)
and Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318: "the machine" below prints them. Every
shadertool run is in a scratch folder (shadertool --check writes .frg_check.png where it runs).
Maintainer only (renders/.noship): it reads ../shaders and ../turn (run turn/variants.py first: section 8 reads the
variants it writes), and imports wintools from frgtools. The Linux claims.sh it replaces is kept in
frgtools/pre-style4/renders-linux/08."""
import json, os, re, shutil, subprocess, sys, tempfile, warnings
from pathlib import Path
from PIL import Image
warnings.simplefilter('ignore', DeprecationWarning)   # Pillow's getdata, still right
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # claims.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); R = Path(__file__).resolve().parent; S = R.parent / 'shaders'; TURN = R.parent / 'turn'
SDK = Path(os.environ['VULKAN_SDK']); REG = SDK / 'share' / 'vulkan' / 'registry'
D = Path(tempfile.mkdtemp())
ENV = bat_env({'FRG_NO_RECORD': '1', 'MESA_SHADER_CACHE_DISABLE': 'true'})


def run(cmd, cwd=D, env=None):
    r = subprocess.run([str(c) for c in cmd], cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                       encoding='utf-8', errors='replace', env=env)
    return r.stdout.replace('\r\n', '\n'), r.returncode


def tool(*args, cwd=D):
    out, rc = run(['cmd', '/c', C / 'shadertool.bat', *args], cwd=cwd, env=ENV)
    return out


def passing(out): return [l for l in out.splitlines() if 'passing' in l]


def source(name): return (C / 'shadertool' / 'src' / name).read_text(encoding='utf-8').splitlines()


def grep(name, pattern, squeeze=False):
    """The lines of shadertool's source that match, as 'line: text' (claims.sh's grep -n)."""
    for n, l in enumerate(source(name), 1):
        if re.search(pattern, l): print(re.sub(' +', ' ', f'{n}:{l}') if squeeze else f'{n}:{l}')


def function(name, start):
    """The lines of shadertool's source from the line that starts with start to the next line that is '}'."""
    lines = source(name); i = next(i for i, l in enumerate(lines) if l.startswith(start))
    return lines[i:next(j for j in range(i, len(lines)) if lines[j] == '}') + 1]


print('== the machine')
for l in run(['vulkaninfoSDK', '--summary'])[0].splitlines():
    if re.search('VK_LAYER_KHRONOS_validation|apiVersion|deviceName|driverInfo', l): print(re.sub(r'\s+', ' ', l.strip()))
print(run(['glslangValidator', '--version'])[0].splitlines()[0])
print()

print('== 1. capabilities')
for f in (S / 'step-8.frag', R / 'inst.frag'):
    out, rc = run(['glslangValidator', '-V', '-S', 'frag', f, '-o', D / 'x.spv'])
    if rc: print(f'does not compile: {f.name}')
    dis = run(['spirv-dis', D / 'x.spv'])[0]
    print(f'{f.name}: ' + ''.join(l.strip() + ' ' for l in dis.splitlines() if re.match(r'^ *OpCapability', l)))
print()

print('== 2. triangle numbers: red = gl_PrimitiveID, green 255 where a triangle is drawn')
(D / 'id.frag').write_text('#version 450\nlayout(location = 0) out vec4 out_color;\n'
                           'void main() { out_color = vec4(float(gl_PrimitiveID) / 255.0, 1.0, 0.0, 1.0); }\n', newline='\n')
for name, geo in (('cube', 'cube'), ('ball', 'sphere-low')):
    tool('--file', D / 'id.frag', '--geometry', geo, '--time', '1.9635', '--headless', '--out', D / f'{name}.png',
         '--size', 256, 256)
for name, pts in [('cube', [(67, 177), (98, 101), (187, 166), (159, 119), (115, 67), (161, 67)]),
                  ('ball', [(133, 89), (124, 100), (110, 89), (134, 125), (121, 139), (127, 73)])]:
    a = Image.open(D / f'{name}.png').convert('RGB')
    ids = sorted({p[0] for p in a.getdata() if p[1] == 255})
    print(name, 'triangles that show:', ids)
    print(name, 'check pixels are in triangles:', [a.getpixel(p)[0] if a.getpixel(p)[1] == 255 else None for p in pts])
    # every pixel within 3 of a check pixel is in the same triangle (Going deeper)
    print(name, 'check pixels with every pixel within 3 in the same triangle:',
          all(a.getpixel((x + dx, y + dy)) == a.getpixel((x, y)) for x, y in pts for dx in range(-3, 4) for dy in range(-3, 4)))
    if name == 'ball':
        for ring in range(6):
            secs = sorted({(t // 2) % 12 for t in ids if t // 2 // 12 == ring})
            print(f'ball ring {ring}: sectors {secs}' + (f'; triangles {[t for t in ids if t // 24 == 0]}' if ring == 0 else ''))
print()

print('== 3. 0.4 * an int')
for v in ('450', '310 es', '300 es'):
    for e in ('0.4 * second', '0.4 * float(second)'):
        (D / 'conv.frag').write_text(f'#version {v}\n' + ('' if v == '450' else 'precision mediump float;\n') +
                                     'layout(location = 0) out vec4 out_color;\n'
                                     f'void main() {{ int second = 1; float strength = 1.0 - {e}; out_color = vec4(strength); }}\n',
                                     newline='\n')
        out, rc = run(['glslangValidator', '-S', 'frag', 'conv.frag'])
        r = 'compiles' if rc == 0 else 'refused: ' + next(l for l in out.splitlines() if 'ERROR' in l)
        print(f'#version {v}, {e}: {r}')
print()

print("== 4. Step 8's answer with green and blue swapped")
A = (S / 'step-8.frag').read_text()
G, B = 'vec3(0.0, 1.0, 0.0),    // face 1: green', 'vec3(0.0, 0.0, 1.0),    // face 2: blue'
assert A.count(G) == 1 and A.count(B) == 1
swap = A.replace(G, '@').replace(B, 'vec3(0.0, 1.0, 0.0),    // face 2: green').replace('@', 'vec3(0.0, 0.0, 1.0),    // face 1: blue')
(D / 'swap.frag').write_text(swap, newline='\n')
print('lines changed:', sum(a != b for a, b in zip(A.splitlines(), swap.splitlines())))
print(*passing(tool('--file', D / 'swap.frag', '--check', C / 'shader-specs' / 'lesson08.spec')), sep='\n')
print()

print("== 5. shadertool's rasteriser and depth settings for its pipelines")
grep('main.cpp', r'rs\.cullMode|rs\.frontFace|ds\.depthTestEnable')
print()

print("== 6. the page's commands, as typed in a folder laid out as the course's")
K = D / 'course'; K.mkdir()
shutil.copytree(C / 'shader-specs', K / 'shader-specs')
shutil.copy(S / 'step-8.frag', K / 'yours.frag'); shutil.copy(TURN / 'ball.frag', K / 'ball.frag')
for cmd in ['shadertool.bat --dump-defaults DIR',
            'shadertool.bat --file yours.frag --geometry cube --time 1.9635 --headless --out cube.png --size 256 256',
            'shadertool.bat --file yours.frag --check shader-specs/lesson08.spec --verbose',
            'shadertool.bat --file ball.frag --check shader-specs/lesson08-ball.spec --verbose',
            'shadertool.bat --file ball.frag --geometry sphere-low --time 1.9635 --headless --out ball.png --size 256 256']:
    out = tool(*cmd.split()[1:], cwd=K)
    print('>', cmd)
    for l in passing(out): print(l)
print('DIR/default_mesh.vert is the one make.py dumped:',
      (K / 'DIR' / 'default_mesh.vert').read_bytes() == (R / 'defaults' / 'default_mesh.vert').read_bytes())
c = Image.open(K / 'cube.png')
print('cube.png', c.size, c.convert('RGB').getpixel((67, 177)))
same = Image.open(K / 'ball.png').convert('RGB').tobytes() == Image.open(C / 'lessons' / 'images' / '08-ball.png').convert('RGB').tobytes()
print('ball.png: ' + ('pixel-identical to 08-ball.png' if same else 'DIFFERS from 08-ball.png'))
print()

print("== 7. shadertool's source: the camera, the cube, the sphere")
grep('main.cpp', r'cam\[[0-2]\] = ')
grep('main.cpp', r'make_sphere\(ctx, 6, 12\)', squeeze=True)
# a mesh (no indirect table) is drawn through its index buffer
grep('main.cpp', r'vkCmdBindIndexBuffer\(cmd, mesh.ibo|vkCmdDrawIndexed\(cmd, mesh.index_count', squeeze=True)
for l in function('shadertool.cpp', 'Mesh make_cube'):
    if re.search(r'\{0,0,1\}|idx.insert', l): print(l.lstrip())
for l in function('shadertool.cpp', 'Mesh make_sphere'):
    if re.search(r'phi = |theta = |const float [xyz] = |stride = |idx.insert', l): print(l.lstrip())
print()

print("== 8. the two ?: variants of Step 10's answer, compiled")
for v in ('a_with_its_sides_built_in_place', 'a_between_two_plain_variables_passes'):
    run(['glslangValidator', '-V', '-S', 'frag', TURN / 'variants' / f'{v}.frag', '-o', D / 'v.spv'])
    dis = run(['spirv-dis', D / 'v.spv'])[0]
    print(f'{v}: OpSelect {dis.count(" OpSelect ")}, OpBranchConditional {dis.count("OpBranchConditional")}')
print()

print('== 9. the face pictures, every pixel by colour (count, rgb)')
for f in ('face', 'face-mirror'):
    print(f + '.png', sorted(Image.open(R / f'{f}.png').convert('RGB').getcolors()))
print()

print('== 10. geometryShader on this GPU, and the rule for PrimitiveId')
info = run(['vulkaninfoSDK'])[0].splitlines()
print(*[l.strip() for l in info if re.match(r'^\s*(geometryShader|tessellationShader)\s*=', l)][:2], sep='\n')


def walk(o):
    if isinstance(o, dict):
        # the fragment-stage PrimitiveId rule, number 04333 (claims.sh named it in full)
        if re.fullmatch(r'VUID-PrimitiveId-\w+-04333', str(o.get('vuid'))): print(o['vuid'] + ':', re.sub('<[^>]+>', '', o['text']))
        for v in o.values(): walk(v)
    elif isinstance(o, list):
        for v in o: walk(v)


walk(json.load(open(REG / 'validusage.json', encoding='utf-8')))
xml = (REG / 'vk.xml').read_text(encoding='utf-8').splitlines()
for i, l in enumerate(xml):
    if re.search(r'spirvcapability name="(Geometry|Tessellation)"', l):
        for m in xml[i:i + 2]:
            if 'enable' in m: print(m.strip())
shutil.rmtree(D, ignore_errors=True)
