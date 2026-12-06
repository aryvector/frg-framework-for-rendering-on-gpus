"""Renders every picture Lesson 07 shows outside its build steps, and prints every number the page quotes.
    python make.py COURSE IMAGES > make.out
COURSE is the course folder (the one holding shadertool.bat). IMAGES is where measure.py writes the page's cropped
pictures: the course's lessons/images to remake them, or a scratch folder to compare with them. The renders (.png, and
the generated .frag and .vert files) are written next to this script, as make.sh wrote them.
Made on Windows 11 with the Vulkan SDK 1.4.357 (validation layer 1.4.357) and Mesa 25.2.8's lavapipe,
llvmpipe (LLVM 21.1.7, 256 bits), Vulkan 1.4.318 (claims.out prints the device). Each render is shadertool.bat, as
typed at a prompt, run in a scratch folder of its own (shadertool --check writes .frg_check.png where it runs).
Maintainer only (renders/.noship): it reads ../shaders (Steps 9 to 11's answers) and imports wintools from frgtools.
The Linux make.sh it replaces is kept in frgtools/pre-style4/renders-linux/07."""
import shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
sys.stdout.reconfigure(newline='\n')                  # make.out has the same line ends on every system

C = Path(sys.argv[1]).resolve(); IMAGES = Path(sys.argv[2]).resolve(); R = Path(__file__).resolve().parent
ENV = bat_env({'FRG_NO_RECORD': '1'})
WORK = tempfile.mkdtemp()


def tool(*args):
    """shadertool.bat with these arguments in a scratch folder: its standard output and exit code."""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat')] + [str(a) for a in args], cwd=WORK,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout, r.returncode


def render(*args):
    out, rc = tool(*args, '--headless')
    if rc != 0: sys.exit(f'shadertool failed ({rc}): {args}\n{out}')


def plane(frag, vert, png):
    render('--file', R / frag, '--vert', R / vert, '--geometry', 'plane', '--out', R / png, '--size', 256, 256)


def changed(text, old, new):
    """text with old replaced by new; old must be there exactly once (make.sh's sed, which also had to change something)."""
    if text.count(old) != 1: sys.exit(f'not found once: {old}')
    return text.replace(old, new)


def write(path, text): path.write_text(text, encoding='utf-8', newline='\n')


plane('checks.frag', 'road.vert', 'road.png')
plane('checks-np.frag', 'road-np.vert', 'road-np.png')
plane('fragw.frag', 'road.vert', 'fragw.png')
plane('rate.frag', 'road.vert', 'rate.png')
write(R / 'roadz.vert', changed((R / 'road.vert').read_text(), 'gl_Position = vec4(onScreen, 0.0, distance);',
                                'gl_Position = vec4(onScreen, distance - 1.0, distance);'))
write(R / 'fragz.frag', '#version 450\nlayout(location = 0) out vec4 out_color;\n'
                        'void main() { out_color = vec4(vec3(gl_FragCoord.z), 1.0); }\n')
plane('fragz.frag', 'roadz.vert', 'fragz.png')
for s in (64, 256, 1024):
    for k in ('fixed', 'fwidth'):
        render('--file', R / f'disc-{k}.frag', '--out', R / f'disc-{k}-{s}.png', '--size', s, s)
for s in (64, 256, 1024):
    render('--file', R / 'bandwidth.frag', '--out', R / f'bw-{s}.png', '--size', s, s)
L = R.parent / 'shaders'
render('--file', L / 'step-9.frag', '--out', R / 'wide-9.png', '--size', 384, 256)
render('--file', L / 'step-10.frag', '--out', R / 'wide-10.png', '--size', 384, 256)
m = subprocess.run([sys.executable, str(R / 'measure.py'), str(R), str(IMAGES)], capture_output=True, text=True)
if m.returncode != 0: sys.exit(m.stderr)
print(m.stdout.replace('\r\n', '\n'), end='')

# Step 11's answer, two other ways to write it, and five mistakes, each against shader-specs/lesson07.spec (Steps 9 to
# 11 and the checks table quote these). Each is Step 11's shader with one line changed.
A = (L / 'step-11.frag').read_text()
P = 'vec2 p = (gl_FragCoord.xy - 0.5 * pc.u_resolution) / pc.u_resolution.y;'
I = 'float inside = 1.0 - smoothstep(-0.5 * w, 0.5 * w, d);'
SRC = {'answer': A,
       'answer-clamp': changed(A, I, 'float inside = clamp(0.5 - d / w, 0.0, 1.0);'),
       'answer-2px': changed(A, I, 'float inside = 1.0 - smoothstep(-w, w, d);'),
       'mistake-oval': changed(A, P, 'vec2 p = gl_FragCoord.xy / pc.u_resolution - 0.5;'),
       'mistake-fixed': changed(A, I, 'float inside = 1.0 - smoothstep(-0.005, 0.005, d) + 0.0 * w;'),
       'mistake-8px': changed(A, I, 'float inside = 1.0 - smoothstep(-4.0 * w, 4.0 * w, d);'),
       'mistake-outward': changed(A, I, 'float inside = 1.0 - smoothstep(0.0, w, d);'),
       'mistake-hard': changed(A, I, 'float inside = 1.0 - step(0.0, d) + 0.0 * w;')}
for k, src in SRC.items():
    write(R / f'{k}.frag', src)
    render('--file', R / f'{k}.frag', '--out', R / f'{k}.png', '--size', 384, 256)
    q = Image.open(R / f'{k}.png').convert('RGB')
    print(f'{k}: red at (262,128) (256,128) (255,136):', *(q.getpixel(p)[0] for p in ((262, 128), (256, 128), (255, 136))))
    out, _ = tool('--file', R / f'{k}.frag', '--check', C / 'shader-specs' / 'lesson07.spec')
    for line in out.splitlines():
        if line.startswith('  FAILED') or 'passing' in line: print('    ' + line)
shutil.rmtree(WORK, ignore_errors=True)
