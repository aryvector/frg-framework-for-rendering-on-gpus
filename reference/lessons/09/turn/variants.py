"""Lesson 09's shader of your own: each variant is one mistake made in the answer, shaders/step-9.frag; the lesson's
checks must fail on each one the page names. python variants.py COURSE > variants.out
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357, vulkaninfoSDK) and Mesa 25.2.8's lavapipe,
llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318: the first lines below print them. Each render and check is
shadertool.bat, as typed at a prompt, in a scratch folder of its own (--check writes .frg_check.png where it runs),
with the spec named by its full path in the course folder. Maintainer only: it imports wintools from frgtools, and it
holds the answer's lines."""
import platform, re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # variants.out has the same line ends on every system
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
ENV = bat_env({'FRG_NO_RECORD': '1'})
REF = (H.parent / 'shaders' / 'step-9.frag').read_text()
V = [
    ('N left unnormalised', '    vec3 N = normalize(v_normal);', '    vec3 N = v_normal;'),
    ('L the wrong way round', '    vec3 L = normalize(pc.u_light.xyz - v_world);', '    vec3 L = normalize(v_world - pc.u_light.xyz);'),
    ('L left unnormalised', '    vec3 L = normalize(pc.u_light.xyz - v_world);', '    vec3 L = pc.u_light.xyz - v_world;'),
    ('H not normalised', '    vec3 H = normalize(L + V);', '    vec3 H = L + V;'),
    ('no max inside the pow', '    float specular = pow(max(0.0, dot(N, H)), 32.0);', '    float specular = pow(dot(N, H), 32.0);'),
    ('a max around the pow', '    float specular = pow(max(0.0, dot(N, H)), 32.0);', '    float specular = max(0.0, pow(dot(N, H), 32.0));'),
    ('exponent 24', 'dot(N, H)), 32.0);', 'dot(N, H)), 24.0);'),
    ('exponent 40', 'dot(N, H)), 32.0);', 'dot(N, H)), 40.0);'),
    ('highlight times the material', '    out_color = vec4((ambient + diffuse) * material + vec3(specular), 1.0);', '    out_color = vec4((ambient + diffuse + specular) * material, 1.0);'),
    ('no max on the diffuse', '    float diffuse = max(0.0, dot(N, L));', '    float diffuse = dot(N, L);'),
]
PIX = [(152, 109), (100, 174), (82, 163), (163, 106), (147, 77)]
def tool(*args):
    with tempfile.TemporaryDirectory() as d:
        return subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], cwd=d,
                              capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src, newline='\n')
    png = f.with_suffix('.png')
    tool('--file', f, '--geometry', 'sphere-low', '--headless', '--size', '256', '256', '--out', png)
    px = Image.open(png).convert('RGB').load()
    r = tool('--file', f, '--check', C / 'shader-specs' / 'lesson09.spec')
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    return count, failed, {p: px[p] for p in PIX}
# what ran: the system, the validation layer's version and the GPU (the page names layer 1.4.357 on lavapipe)
print('system:', platform.platform())
vi = subprocess.run(['vulkaninfoSDK', '--summary'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()
for l in vi:
    if any(k in l for k in ('VK_LAYER_KHRONOS_validation', 'deviceName', 'apiVersion')): print(' '.join(l.split()))
c, f, p = run(REF, 'answer')
print(f'{"the answer":30s} {c}  failing: {f}\n{"":30s} pixels: {p}')
for name, a, b in V:
    assert REF.count(a) == 1, name
    c, f, p = run(REF.replace(a, b), name)
    print(f'{name:30s} {c}  failing: {f}\n{"":30s} pixels: {p}')
