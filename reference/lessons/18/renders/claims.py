"""Lesson 18's measured claims that make.py does not print:
  0. the machine: the system, the GPU, its Vulkan version, the validation layer, and glslang's version.
  1. Step 1's box: what shadertool --info prints for max viewports.
  2. Steps 9 and 10: Step 9's two commands as the page prints them, with the answer as yours.frag, run in a folder laid
     out as the course's (a copy of shadertool.bat, the built shadertool.exe and shader-specs; recording off).
  3. Step 9's answer list: turn/variants.py run again, in a copy, against the kept turn/variants.out.
  4. Step 3's box: no geometry or tessellation shader anywhere in the course or in the other lessons' files.
  5. Steps 3 and 7: the answer compiled as shadertool compiles (Vulkan 1.3): its capabilities, its BuiltIn decorations.
  6. Step 2: what #extension ... : require does with an extension glslang does not support, against : enable.
  7. Going deeper: whether lavapipe has VK_NV_viewport_array2.
  8. At work: naive.frag (Step 4's first wrong disc) drawn with one full-screen viewport, 320 by 200.
Measured on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe. Every shadertool run uses copies in a
temporary folder; the course is only read.
Maintainers only (reads the answer, ../shaders/step-9.frag, and the bundle's lessons; listed in renders/.noship):
    python3 claims.py COURSE [BUILT] > claims.out
BUILT: a copy of the course whose shadertool is built (build\\Release\\shadertool.exe), if COURSE's is not; COURSE is
then only searched (section 4)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image

C = Path(sys.argv[1]).resolve()
B = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else C
R = Path(__file__).resolve().parent
L = R.parent
A = L / 'shaders' / 'step-9.frag'
BUNDLE_LESSONS = L.parent
# cmd finds shadertool.bat in the current folder, as at a learner's prompt
ENV = {k: v for k, v in os.environ.items() if k.upper() != 'NODEFAULTCURRENTDIRECTORYINEXEPATH'}
ENV['FRG_NO_RECORD'] = '1'


def run(cmd, cwd=None):
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    return r.stdout + r.stderr, r.returncode


with tempfile.TemporaryDirectory() as d:
    D = Path(d)
    # a folder laid out as the course's: shadertool.bat finds shadertool\build\Release\shadertool.exe beside it
    shutil.copy(B / 'shadertool.bat', D)
    (D / 'shadertool' / 'build' / 'Release').mkdir(parents=True)
    shutil.copy(B / 'shadertool' / 'build' / 'Release' / 'shadertool.exe', D / 'shadertool' / 'build' / 'Release')
    shutil.copytree(B / 'shader-specs', D / 'shader-specs')
    TOOL = str(D / 'shadertool.bat')

    print('== 0. the machine')
    caption = subprocess.run(['powershell', '-NoProfile', '-Command', '(Get-CimInstance Win32_OperatingSystem).Caption'],
                             capture_output=True, text=True).stdout.strip()
    print(f'the system: {caption}')
    summary = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
    for l in summary.splitlines():
        if re.search(r'VK_LAYER_KHRONOS_validation|deviceName|apiVersion', l):
            print(re.sub(r'\s+', ' ', l).strip())
    print(subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
    print()

    print('== 1. shadertool --info')
    out, _ = run(['cmd', '/c', TOOL, '--info'])
    print('\n'.join(l for l in out.splitlines() if 'max viewports' in l))
    print()

    print("== 2. Step 9's commands, as printed, the answer as yours.frag")
    shutil.copy(A, D / 'yours.frag')
    for s in ('lesson18', 'lesson18-size'):
        command = f'shadertool.bat --file yours.frag --check shader-specs/{s}.spec --verbose'
        print(f'> {command}')
        out, code = run(['cmd', '/c', command], cwd=D)
        print(out.rstrip('\n'))
        print(f'exit code {code}')
    print()

    print('== 3. turn/variants.py again, in a copy, against the kept turn/variants.out')
    V = D / 'v'
    (V / 'turn' / 'variants').mkdir(parents=True)
    (V / 'shaders').mkdir()
    for f in ('variants.py', 'probe.frag'):
        shutil.copy(L / 'turn' / f, V / 'turn')
    shutil.copy(A, V / 'shaders')
    shutil.copy(L / 'lesson.md', V)
    out, _ = run([sys.executable, str(V / 'turn' / 'variants.py'), str(D)])
    (V / 'variants.out').write_text(out, encoding='utf-8')
    kept = (L / 'turn' / 'variants.out').read_text(encoding='utf-8')
    print('variants.out from this run: ' + ('identical to the kept one' if out == kept else 'DIFFERS'))
    if out != kept:
        print(out)
    print()

    print("== 4. geometry and tessellation shaders, outside Lesson 18's renders")
    found = set()
    body = re.compile(rb'EmitVertex|EmitStreamVertex|EndPrimitive\(|gl_TessCoord|gl_TessLevel')
    for root in (C, BUNDLE_LESSONS, BUNDLE_LESSONS.parent / 'engine_reference'):
        for p in root.rglob('*'):
            if not p.is_file():
                continue
            s = p.as_posix()
            if p.suffix in ('.geom', '.tesc', '.tese') and root != BUNDLE_LESSONS.parent / 'engine_reference':
                if '/lessons/18/renders/' not in s and '/lessons/renders/18/' not in s:
                    found.add(s)
            if '/lessons/18/' in s or '/lessons/renders/18/' in s or p.suffix in ('.html', '.md', '.js'):
                continue
            try:
                if body.search(p.read_bytes()):
                    found.add(s)
            except OSError:
                pass
    print(f'files with a geometry or tessellation shader: {len(found)}')
    for s in sorted(found):
        print('  ' + s)
    print()

    print('== 5. the answer\'s SPIR-V (glslangValidator -V --target-env vulkan1.3, then spirv-dis)')
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(A), '-o', str(D / 'a.spv')],
                   capture_output=True, check=True)
    dis = subprocess.run(['spirv-dis', str(D / 'a.spv')], capture_output=True, text=True, check=True).stdout
    print('capabilities: ' + ''.join(m + ' ' for m in re.findall(r'OpCapability ([A-Za-z]*)', dis)))
    print('BuiltIn decorations: ' + ''.join(m + ' ' for m in re.findall(r'BuiltIn ([A-Za-z]*)', dis)))
    print(f'image sampling instructions: {sum(1 for l in dis.splitlines() if "OpImageSample" in l)}')
    print()

    print('== 6. #extension with an extension glslang does not support: require, then enable (run in a temporary folder)')
    for how in ('require', 'enable'):
        (D / f'{how}.frag').write_text(f'#version 450\n#extension GL_NOT_A_REAL_extension : {how}\n'
                                       'layout(location = 0) out vec4 c;\nvoid main() { c = vec4(1.0); }\n')
        out, code = run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', f'{how}.frag', '-o', f'{how}.spv'], cwd=D)
        for l in [l for l in out.splitlines() if re.search('ERROR|WARNING', l)][:2]:
            print(l)
        print(f'{how}: exit code {code}')
    print()

    print('== 7. VK_NV_viewport_array2 on this device')
    full = subprocess.run(['vulkaninfo'], capture_output=True, text=True, errors='replace').stdout.splitlines()
    print(f'lines naming it in vulkaninfo: {sum(1 for l in full if "VK_NV_viewport_array2" in l)}')
    print(f'device extensions listed in vulkaninfo: {sum(1 for l in full if "VK_KHR_swapchain " in l)}')
    print()

    print('== 8. naive.frag with one viewport, 320 by 200 (run in a temporary folder)')
    _, code = run(['cmd', '/c', TOOL, '--file', str(R / 'naive.frag'), '--headless', '--size', '320', '200', '--out',
                   'one.png'], cwd=D)
    print(f'render exit code {code}')
    p = Image.open(D / 'one.png').convert('RGB').load()
    W = (255, 255, 255)
    xs = [x for x in range(320) if p[x, 100] == W]
    ys = [y for y in range(200) if p[160, y] == W]
    print(f'white on row 100 from x {xs[0]} to {xs[-1]} ({len(xs)} pixels); on column 160 from y {ys[0]} to {ys[-1]} ({len(ys)} pixels)')
    near = lambda x, y: ((x + 0.5 - 160) ** 2 + (y + 0.5 - 100) ** 2) ** 0.5
    print(f'pixels within 39.5 of (160, 100), all white: {all(p[x, y] == W for x in range(320) for y in range(200) if near(x, y) < 39.5)}')
    print(f'pixels beyond 40.5 of (160, 100), none white: {all(p[x, y] != W for x in range(320) for y in range(200) if near(x, y) > 40.5)}')
