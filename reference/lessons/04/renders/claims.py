"""Lesson 04's claims about the page's code and the compiled shader.
    python claims.py COURSE > claims.out
COURSE is the course folder (the one holding shadertool.bat). It works in a temporary folder of its own, so no
shadertool output lands in the course folder. Needs the Vulkan SDK's glslangValidator and spirv-dis on PATH, and the
maintainer's lesson.md, ../turn/ring.frag and ../shaders/step-10.frag, so it runs only in the maintainer's bundle
(renders/.noship); claims.out ships.
Made on Windows 11 with the Vulkan SDK 1.4.357 (glslangValidator, spirv-dis) and Mesa's lavapipe, llvmpipe (LLVM 21.1.7,
256 bits); shadertool.bat runs as typed at a prompt (the layer and device are printed at the end).

1. The page's GLSL blocks: each one is, character for character, part of a shader that make.py or turn/variants.py
   renders (so every GLSL line on the page is a line that ran).
2. Step 1: where each member of the push-constant block sits, from the compiled SPIR-V (OpMemberDecorate ... Offset),
   and where u_resolution sits when it is declared alone.
3. Step 5: which SPIR-V instruction each built-in function of the table compiles to (OpExtInst or another).
4. Step 5, through shadertool's own checks: a ramp made with dot alone fails the built-in check; Step 2's if fails the
   branch-free one; Step 10's @mine note: smoothstep(0.0, 1.0, t) in place of the clamp passes every check;
   Step 8's @why: the ramp written into all three channels (grey) fails the mean and the right-edge checks.
5. Step 1: the block may stop at the last member the shader reads. Step 10's shader with the members after
   u_resolution left out passes every check, with --strict (exit non-zero on any validation error)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.stdout.reconfigure(newline='\n')                  # claims.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent; L = H.parent
ENV = dict(os.environ, FRG_NO_RECORD='1')


def run(*args):
    r = subprocess.run([str(a) for a in args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                       encoding='utf-8', errors='replace')
    return r.stdout, r.returncode


def tool(*args):
    """shadertool.bat with these arguments, as typed at a prompt in this folder; its output (both streams) and exit code."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout, r.returncode


# 1. every GLSL block on the page is part of a shader that runs
strip = lambda s: '\n'.join(l.strip() for l in s.split('\n'))   # a snippet on the page is the shader's lines without their indent
shaders = {f.relative_to(L).as_posix(): strip(f.read_text(encoding='utf-8'))
           for f in sorted(list(H.glob('*.frag')) + list((L / 'turn').glob('ring.frag')))}
lines = (L / 'lesson.md').read_text(encoding='utf-8').split('\n')
i = 0
while i < len(lines):
    if lines[i].startswith('```'):
        j = i + 1
        while not lines[j].startswith('```'): j += 1
        block = '\n'.join(lines[i + 1:j])
        if not block.startswith('shadertool'):
            where = [n for n, t in shaders.items() if strip(block) in t]
            print(f'1. block at line {i + 1}: {"in " + ", ".join(where) if where else "IN NO SHADER"}')
        i = j
    i += 1

D = Path(tempfile.mkdtemp()); os.chdir(D)
print(run('glslangValidator', '--version')[0].splitlines()[0])
print()

# 2. the block's byte offsets, from the SPIR-V
run('glslangValidator', '-V', H / 'uv.frag', '-o', 'uv.spv')
dis = run('spirv-dis', 'uv.spv')[0]
for k, name in re.findall(r'OpMemberName %PC (\d+) (\S+)', dis):
    off = re.search(rf'OpMemberDecorate %PC {k} Offset (\d+)', dis).group(1)
    print(f'2. member {k}, {name}: offset {off}')
Path('alone.frag').write_text('#version 450\nlayout(location = 0) out vec4 out_color;\n'
                              'layout(push_constant) uniform PC { vec2 u_resolution; } pc;\n'
                              'void main() { out_color = vec4(gl_FragCoord.xy / pc.u_resolution, 0.0, 1.0); }\n')
run('glslangValidator', '-V', 'alone.frag', '-o', 'alone.spv')
print(f"2. u_resolution declared alone: offset {re.search(r'OpMemberDecorate %PC 0 Offset (\d+)', run('spirv-dis', 'alone.spv')[0]).group(1)}")
print()

# 3. what each built-in compiles to
for f in ('length(p)', 'distance(p, q)', 'dot(p, q)', 'normalize(p).x', 'clamp(p.x, 0.0, 1.0)', 'mix(p.x, q.x, p.y)',
          'step(0.5, p.x)', 'smoothstep(0.2, 0.3, p.x)'):
    Path('f.frag').write_text('#version 450\nlayout(location = 0) out vec4 out_color;\n'
                              f'void main() {{ vec2 p = gl_FragCoord.xy / 256.0; vec2 q = p.yx; float r = {f}; out_color = vec4(r); }}\n')
    run('glslangValidator', '-V', 'f.frag', '-o', 'f.spv')
    dis = run('spirv-dis', 'f.spv')[0]
    ext = ''.join(m + ' ' for m in re.findall(r'OpExtInst %(?:float|v2float) %1 ([A-Za-z]*)', dis))
    print(f'3. {f:26s} OpExtInst: {ext or "none "} OpDot: {dis.count("OpDot")} '
          f'OpBranchConditional: {dis.count("OpBranchConditional")}')
print()

# 4. shadertool's checks on a dot ramp, Step 2's if, a smoothstep ramp and a grey ramp
uv = (H / 'uv.frag').read_text(encoding='utf-8')
step10 = (L / 'shaders' / 'step-10.frag').read_text(encoding='utf-8')
made = {
    'dot.frag': uv.replace('    vec2 uv = gl_FragCoord.xy / pc.u_resolution;   // 0 to 1 across the picture, (0, 0) at the top left',
                           '    float t = dot(gl_FragCoord.xy, vec2(1.0 / pc.u_resolution.x, 0.0));')
                  .replace('    out_color = vec4(uv, 0.0, 1.0);', '    out_color = vec4(t, 0.0, 0.0, 1.0);'),
    'smooth_ramp.frag': step10.replace('clamp(t, 0.0, 1.0)', 'smoothstep(0.0, 1.0, t)'),
    'grey.frag': step10.replace('out_color = vec4(clamp(t, 0.0, 1.0), 0.0, 0.0, 1.0);',
                                'out_color = vec4(vec3(clamp(t, 0.0, 1.0)), 1.0);'),
}
for name, mark in (('dot.frag', 'dot(gl_FragCoord'), ('smooth_ramp.frag', 'smoothstep(0.0, 1.0, t)'), ('grey.frag', 'vec3(clamp')):
    Path(name).write_text(made[name])
    if mark not in made[name]: print(f'4. {name} NOT MADE')
for f in ('dot.frag', H / 'hard.frag', 'smooth_ramp.frag', 'grey.frag'):
    out = tool('--file', f, '--check', C / 'shader-specs' / 'lesson04.spec')[0].splitlines()
    keep = sorted({j for i, l in enumerate(out) if re.search(r'^  FAILED|passing', l) for j in (i, i + 1) if j < len(out)})
    for j in keep: print(f'4. {Path(f).name}: ' + out[j].lstrip(' '))
print()

# 5. the block cut after u_resolution, with --strict
short = ''.join(l for l in step10.splitlines(keepends=True)
                if l.rstrip('\n') not in ('    vec2  u_mouse;', '    float u_time;', '    int   u_frame;'))
Path('short.frag').write_text(short)
if re.search('u_mouse|u_time|u_frame', short): print('5. short.frag NOT MADE')
log, rc = tool('--file', 'short.frag', '--check', C / 'shader-specs' / 'lesson04.spec', '--strict')
count = re.search(r'[0-9]* of [0-9]* passing', log)
named = sum(1 for l in log.splitlines() if re.search('validation|VUID', l, re.I))
print(f'5. short.frag (block ends at u_resolution): exit {rc}, {count.group(0) if count else "?"}, {named} lines naming '
      'validation or a VUID')
print()
info = run('vulkaninfo', '--summary')[0]
layer = re.search(r'^VK_LAYER_KHRONOS_validation .*?(\d+\.\d+\.\d+)\s+version', info, re.M)
device = re.search(r'deviceName\s*=\s*(.*)', info)
print(f"validation layer: VK_LAYER_KHRONOS_validation {layer.group(1) if layer else 'not found'}; "
      f"device: {device.group(1).strip() if device else 'not found'}")
os.chdir(H)
shutil.rmtree(D, ignore_errors=True)
