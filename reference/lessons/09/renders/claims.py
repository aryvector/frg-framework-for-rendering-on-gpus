"""Lesson 09's measured claims that make.py and turn/variants.py do not print.
    python claims.py COURSE > claims.out
  1. Step 2: on shadertool's sphere the normal at a point is the point itself (v_normal and v_world agree everywhere).
  2. Step 5: what u_camera and u_light hold when the checks draw (time 0).
  3. Step 5: the answer without its v_uv line, and without the block's last four members: the same picture, nothing
     from the validation layer, and (for the second) the lesson's checks.
  4. Steps 8 and 9: N . L and N . H at the checks' pixels, so the page can say which side each pixel is on.
  5. Steps 6, 9 and 10: the page's two commands, as typed, in a folder laid out as the course's (yours.frag is the
     answer, shader-specs a copy of the course's); shadertool.bat itself is run from the course.
  6. Step 10: what dot, normalize, max and pow compile to in the answer's SPIR-V (glslangValidator and spirv-dis).
  7. Step 6: the view command without --headless and --out opens a window (it is stopped after 8 seconds).
  8. Step 5's Deeper box: shadertool.bat --dump-defaults DIR writes out shadertool's own vertex shader.
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357, vulkaninfoSDK, glslangValidator, spirv-dis)
and Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318: "the machine" below prints them. Each
render is shadertool.bat, as typed at a prompt, in a scratch folder (never the course folder: shadertool --check
writes .frg_check.png where it runs). Section 5 compares with make.py's lit-low.png: run make.py first.
Maintainer only (renders/.noship): it reads ../shaders/step-9.frag (the answer) and imports wintools from frgtools.
The Linux claims.sh it replaces is kept in frgtools/pre-style4/renders-linux/09."""
import os, platform, shutil, subprocess, sys, tempfile, time
from pathlib import Path
from PIL import Image
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # claims.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); R = Path(__file__).resolve().parent; A = R.parent / 'shaders' / 'step-9.frag'
ANSWER = A.read_text()
D = Path(tempfile.mkdtemp())
ENV = bat_env({'FRG_NO_RECORD': '1', 'MESA_SHADER_CACHE_DISABLE': 'true'})


def tool(*args, cwd=D):
    """shadertool.bat with these arguments: its standard output, error output and exit code."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], cwd=cwd, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout.replace('\r\n', '\n'), r.stderr.replace('\r\n', '\n'), r.returncode


def write(name, text): (D / name).write_text(text, encoding='utf-8', newline='\n')


def low(frag, png):
    """frag drawn on the low sphere with --strict: its exit code and the validation layer's lines on the error output."""
    out, err, rc = tool('--file', frag, '--geometry', 'sphere-low', '--headless', '--out', D / png, '--size', 256, 256,
                        '--strict')
    return f'exit code {rc}, validation messages: {sum("[vulkan:" in l for l in err.splitlines())}'


def lines(text): return text.splitlines(True)


# the answer's declarations, then a main of our own (the answer's file up to its main line)
MAIN = ANSWER.find('\nvoid main()\n')
if MAIN < 0: sys.exit('the answer has no main line')
DECL = ANSWER[:MAIN + 1]

print('== the machine')
print('system:', platform.platform())
info =subprocess.run(['vulkaninfoSDK', '--summary'], capture_output=True, text=True, encoding='utf-8',
                      errors='replace').stdout.splitlines()
for l in info:
    if any(k in l for k in ('VK_LAYER_KHRONOS_validation', 'deviceName', 'apiVersion')): print(' '.join(l.split()))
print()
print('== 1. v_normal against v_world: red where the sphere is, green 1000 times how far apart they are')
write('same.frag', DECL + 'void main()\n{\n    out_color = vec4(1.0, vec2(length(v_normal - v_world) * 1000.0), 1.0);\n}\n')
print('same.frag:', low(D / 'same.frag', 'same.png'))
print()
print('== 2. u_camera and u_light, each divided by 4 and written as a colour')
for m in ('u_camera', 'u_light'):
    write(f'{m}.frag', DECL + f'void main()\n{{\n    out_color = vec4(pc.{m}.xyz / 4.0, 1.0);\n}}\n')
    print(f'{m}.frag:', low(D / f'{m}.frag', f'{m}.png'))
print()
print('== 3. the answer, and the answer without its v_uv line')
print('answer:', low(A, 'answer.png'))
write('nouv.frag', ''.join(l for l in lines(ANSWER) if 'in vec2 v_uv;' not in l))
print('lines removed:', len(lines(ANSWER)) - len(lines((D / 'nouv.frag').read_text())))
print('nouv.frag:', low(D / 'nouv.frag', 'nouv.png'))
LAST = ('    vec2  u_resolution;\n', '    vec2  u_mouse;\n', '    float u_time;\n', '    int   u_frame;\n')
write('nolast.frag', ''.join(l for l in lines(ANSWER) if l not in LAST))
print('lines removed:', len(lines(ANSWER)) - len(lines((D / 'nolast.frag').read_text())))
print('nolast.frag:', low(D / 'nolast.frag', 'nolast.png'))
out, err, rc = tool('--file', D / 'nolast.frag', '--check', C / 'shader-specs' / 'lesson09.spec')
for l in (out + err).splitlines():
    if 'passing' in l: print('nolast.frag checks: ' + l.lstrip(' '))
print()
print('== 4. N . L in red and N . H in green, each written as (x + 1) / 2')
body = lines(ANSWER[MAIN + 1:])
upto = next(i for i, l in enumerate(body) if 'vec3 H = ' in l)
write('dots.frag', DECL + ''.join(body[:upto + 1]) +
      '    out_color = vec4(dot(N, L) * 0.5 + 0.5, dot(N, H) * 0.5 + 0.5, 0.0, 1.0);\n}\n')
print('dots.frag:', low(D / 'dots.frag', 'dots.png'))


def img(n): return Image.open(n).convert('RGB')


s = img(D / 'same.png'); px = list(s.get_flattened_data())
on = [p for p in px if p[0] == 255]
print(f'1. sphere pixels: {len(on)}; of them with any green (v_normal and v_world more than 0.001 apart): {sum(1 for p in on if p[1] > 0)}')
for m in ('u_camera', 'u_light'):
    p = img(D / f'{m}.png').getpixel((128, 128))
    print(f'2. {m} at pixel (128, 128): rgb{p}, so .xyz is ({p[0] * 4 / 255:.2f}, {p[1] * 4 / 255:.2f}, {p[2] * 4 / 255:.2f}) within 0.02')
a, n = img(D / 'answer.png'), img(D / 'nouv.png')
print('3. the answer and the answer without v_uv: pixels', 'identical' if list(a.get_flattened_data()) == list(n.get_flattened_data()) else 'DIFFER')
print('3. the answer and the answer without the last four members: pixels', 'identical' if list(a.get_flattened_data()) == list(img(D / 'nolast.png').get_flattened_data()) else 'DIFFER')
print("   the answer here and make.py's lit-low.png: pixels", 'identical' if list(a.get_flattened_data()) == list(img(R / 'lit-low.png').get_flattened_data()) else 'DIFFER')
d = img(D / 'dots.png')
for p in [(152, 109), (147, 77), (163, 106), (100, 174), (82, 163)]:
    r, g, _ = d.getpixel(p)
    print(f'4. pixel {p}: N . L = {r / 255 * 2 - 1:+.2f}, N . H = {g / 255 * 2 - 1:+.2f} (within 0.01)')
print()
print("== 5. the page's commands, from a folder laid out as the course's (yours.frag is the answer)")
W = D / 'course'; W.mkdir()
shutil.copytree(C / 'shader-specs', W / 'shader-specs'); shutil.copy(A, W / 'yours.frag')
for cmd in ('--file yours.frag --geometry sphere-low --headless --size 256 256 --out mine.png',
            '--file yours.frag --check shader-specs/lesson09.spec --verbose'):
    print('> shadertool.bat ' + cmd)
    out, err, rc = tool(*cmd.split(), cwd=W)
    for l in (out + err).splitlines():
        if '--check' not in cmd or 'passing' in l or 'FAIL' in l: print(l)
    print(f'exit code {rc}')
    if '--check' in cmd:
        # the simulation's record of this run (sim/step-9.txt) and the page's picture of it (lessons/images/09-step-9.png)
        def text(t): return [l.rstrip() for l in t.splitlines() if l.strip() and not l.startswith('[shadertool] wrote')]
        sim = (R.parent / 'sim' / 'step-9.txt').read_text(encoding='utf-8')
        print('its output and sim/step-9.txt, blank lines and its "[shadertool] wrote" line aside:', 'the same' if text(out + err) == text(sim) else 'DIFFER')
        page = img(C / 'lessons' / 'images' / '09-step-9.png')
        print('its .frg_check.png and the page picture 09-step-9.png: pixels',
              'identical' if list(img(W / '.frg_check.png').get_flattened_data()) == list(page.get_flattened_data()) else 'DIFFER')
    if '--out' in cmd:
        same = list(img(W / 'mine.png').get_flattened_data()) == list(img(R / 'lit-low.png').get_flattened_data())
        print("mine.png and make.py's lit-low.png: pixels", 'identical' if same else 'DIFFER')
print()
print("== 6. the answer's SPIR-V: the instructions the four compiled-shader checks look for")
print(subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
v = subprocess.run(['glslangValidator', '-V', str(A), '-o', str(D / 'a.spv')], capture_output=True, text=True)
if v.returncode != 0: sys.exit(v.stdout + v.stderr)
dis = subprocess.run(['spirv-dis', str(D / 'a.spv')], capture_output=True, text=True).stdout.splitlines()
for l in dis:
    if 'OpDot' in l or 'OpExtInst ' in l or 'OpBranchConditional' in l: print(l.strip().split(' = ', 1)[-1])
print('OpBranchConditional lines:', sum('OpBranchConditional' in l for l in dis))
print()
print("== 7. Step 6: the view command without --headless and --out (yours.frag is the answer), stopped after 8 seconds")
cmd = '--file yours.frag --geometry sphere-low --size 256 256'
print('> shadertool.bat ' + cmd)
p = subprocess.Popen(['cmd', '/c', str(C / 'shadertool.bat')] + cmd.split(), cwd=W, stdout=subprocess.PIPE,
                     stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', env=ENV)
time.sleep(8)
print('still running after 8 seconds:', 'yes' if p.poll() is None else f'no, exit code {p.returncode}')
# the shadertool.exe that this cmd started (other runs may be going on at the same time), and its window
ps = (f"foreach ($x in Get-CimInstance Win32_Process -Filter 'ParentProcessId={p.pid}') {{ $g = Get-Process -Id $x.ProcessId; "
      "'{0}: has a window: {1}, its title: {2}' -f $x.Name, ($g.MainWindowHandle -ne 0), $g.MainWindowTitle }")
if os.name == 'nt':
    print(subprocess.run(['powershell', '-NoProfile', '-Command', ps], capture_output=True, text=True).stdout.strip())
else:   # on an X display, the window by its title
    print(subprocess.run(['xprop', '-name', 'shadertool', 'WM_NAME'], capture_output=True, text=True).stdout.strip())
subprocess.run(['taskkill', '/F', '/T', '/PID', str(p.pid)], capture_output=True)
print('its output:', p.communicate()[0].strip())
print()
print("== 8. Step 5's Deeper box: --dump-defaults writes out shadertool's own shaders")
print('> shadertool.bat --dump-defaults defaults')
out, err, rc = tool('--dump-defaults', 'defaults', cwd=W)
print((out + err).strip())
print(f'exit code {rc}; files in defaults: {", ".join(sorted(f.name for f in (W / "defaults").iterdir()))}')
shutil.rmtree(D, ignore_errors=True)
