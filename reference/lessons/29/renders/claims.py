"""Lesson 29's smaller claims: what the course's GPU reports (vulkaninfo), what glslang makes of the answer, the two
textures the checks draw with, and Step 13's two check commands typed into a command prompt as printed, from a folder
laid out as the course's, with the answer ../shaders/step-12.frag as yours.frag, then with Lesson 27, Step 9's
push-constant block added to it. Run on Windows 11 with the Vulkan SDK 1.4.357 (vulkaninfo, glslangValidator,
spirv-dis) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`. Writes nothing in the course folder: the typed
lines run in a temporary folder, with a copy of shadertool.bat and junctions to the course's shadertool/ and
shader-specs/, so they run the course's shadertool (and would build it in the course's shadertool/build if not built).
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 claims.py COURSE > claims.out"""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
A = R.parent / 'shaders' / 'step-12.frag'
# The agent's environment sets NoDefaultCurrentDirectoryInExePath; a learner's prompt does not, and without it a
# command prompt finds shadertool.bat in the folder it is in.
ENV = {k: v for k, v in bat_env({'FRG_NO_RECORD': '1'}).items() if k.upper() != 'NODEFAULTCURRENTDIRECTORYINEXEPATH'}
D = Path(tempfile.mkdtemp(prefix='c29-'))

print("== 1. the course's GPU (vulkaninfo)")
vi = subprocess.run(['vulkaninfo'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()
want = re.compile(r'^\s+(apiVersion|deviceName|driverInfo|mipmapPrecisionBits|maxSamplerLodBias)\s+=')
for l in sorted({' ' + re.sub(r'\s{2,}', ' ', l.strip()) for l in vi if want.match(l)}):
    print(l)

print("== 2. glslang on the answer (shaders/step-12.frag): instructions counted in its SPIR-V")
subprocess.run(['glslangValidator', '-V', '-S', 'frag', str(A), '-o', str(D / 'a.spv')], capture_output=True, check=True)
dis = subprocess.run(['spirv-dis', str(D / 'a.spv')], capture_output=True, text=True, check=True).stdout.splitlines()
for op in ('OpImageSampleExplicitLod', 'OpImageSampleImplicitLod', 'OpImageQueryLod', 'OpDPdx', 'OpDPdy', 'OpDPdxFine',
           'OpDPdyFine', 'OpSelect', 'OpBranchConditional'):
    print(f'  {op}: {sum(1 for l in dis if f" {op} " in l)}')
print(f'  Log2: {sum(1 for l in dis if " Log2 " in l)}')
print('  ' + subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])

print("== 3. the textures the two sets draw with (shader-specs/)")
def runs(px):
    r = [1]
    for a, b in zip(px, px[1:]): r[-1:] = [r[-1] + 1] if a == b else [r[-1], 1]
    return ' '.join(map(str, r))
for t in ('checks.png', 'checks-256x4.png'):
    im = Image.open(C / 'shader-specs' / t).convert('RGB'); w, h = im.size
    print(f"  {t}: {w} x {h} texels; colours: " + ", ".join(f"rgb{c}: {n}" for n, c in sorted(im.getcolors())))
    print('    row 0, run lengths: ' + runs([im.getpixel((x, 0)) for x in range(w)]))
    print('    column 0, run lengths: ' + runs([im.getpixel((0, y)) for y in range(h)]))

W = D / 'course'; W.mkdir()
shutil.copy(C / ('shadertool.bat' if sys.platform == 'win32' else 'shadertool.sh'), W)
for d in ('shadertool', 'shader-specs'):
    subprocess.run(['cmd', '/c', 'mklink', '/J', str(W / d), str(C / d)], capture_output=True, check=True)
HIDDEN = subprocess.STARTUPINFO()
HIDDEN.dwFlags |= subprocess.STARTF_USESHOWWINDOW         # wShowWindow stays 0, SW_HIDE
COMMANDS = ['shadertool.bat --file yours.frag --check shader-specs/lesson29.spec --verbose',
            'shadertool.bat --file yours.frag --check shader-specs/lesson29-wide.spec --verbose']


def typed():
    """Step 13's two lines typed into a command prompt in W, each followed by its exit code"""
    for c in COMMANDS:
        prompt = (['cmd', '/q'], c + '\necho   exit code %errorlevel%\nexit\n') if sys.platform == 'win32' else (
            ['bash'], c.replace('shadertool.bat', './shadertool.sh') + '\necho "  exit code $?"\n')
        r = subprocess.run(prompt[0], input=prompt[1], cwd=W, capture_output=True,
                           text=True, encoding='utf-8', errors='replace', env=ENV, startupinfo=HIDDEN,
                           creationflags=subprocess.CREATE_NEW_CONSOLE)
        print(f'> {c}')
        for l in (r.stdout + r.stderr).splitlines():
            l = l[len(str(W)) + 1:] if l.startswith(str(W) + '>') else l
            if 'passing' in l or l.strip().startswith('FAIL') or l.strip().startswith('exit code'):
                print('  ' + l.strip())


print("== 4. Step 13's commands typed as printed, yours.frag being the answer, which has no push-constant block")
shutil.copy(A, W / 'yours.frag')
typed()
print("== 5. the same, with Lesson 27, Step 9's push-constant block added after the declarations")
a = A.read_text()
block = """
layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;
"""
cut = a.index('uniform sampler2D u_tex;\n') + len('uniform sampler2D u_tex;\n')
(W / 'yours.frag').write_text(a[:cut] + block + a[cut:])
print(f"  push-constant blocks in yours.frag: {(W / 'yours.frag').read_text().count('layout(push_constant) uniform PC')}")
typed()
for d in ('shadertool', 'shader-specs'):           # remove the junctions only, never what they point at
    (W / d).unlink() if (W / d).is_symlink() else (W / d).rmdir()
shutil.rmtree(D)
