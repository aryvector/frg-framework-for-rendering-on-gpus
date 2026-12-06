"""Lesson 20's measurements: the same picture written with an if, with mix, and with a ternary; their SPIR-V
(glslangValidator, then spirv-dis --raw-id), and the x86 the course's GPU, lavapipe, makes of each: GALLIVM_DEBUG=asm
prints it, with Mesa's shader cache off. fs_variant_whole is the shader for blocks of pixels a triangle covers whole.
Then Lesson 12's long if, and the lesson's checks against seven ways to write the shader.
Measured on Windows 11 with the Vulkan SDK 1.4.357 and Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits).
    python make.py COURSE > make.out
COURSE is a course folder (shadertool.bat, shadertool/, shader-specs/). Every shadertool run goes through
`cmd /c shadertool.bat`, as a learner runs it, with a console window of its own, hidden: lavapipe prints its machine
code only when shadertool has a console window of its own (Lesson 13's make.py measured that). What lavapipe found in the CPU is its own report,
GALLIUM_DUMP_CPU=true."""
import os, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
B = Path(tempfile.mkdtemp(prefix='frg20-'))
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env                       # Git's Unix tools off PATH, as at a learner's prompt


def tool(*args, env=None, cwd=None):
    hidden = subprocess.STARTUPINFO()
    hidden.dwFlags |= subprocess.STARTF_USESHOWWINDOW   # wShowWindow stays 0, SW_HIDE
    return subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=cwd or B, capture_output=True,
                          text=True, env=bat_env({'FRG_NO_RECORD': '1', **(env or {})}), startupinfo=hidden,
                          creationflags=subprocess.CREATE_NEW_CONSOLE)


def machine(frag, name, extra=None):
    """fs_variant_whole's lines of one shader, written to B/name.s"""
    r = tool('--file', frag, '--headless', '--size', 64, 64, '--out', B / f'{name}.png',
             env={'MESA_SHADER_CACHE_DISABLE': 'true', 'GALLIVM_DEBUG': 'asm', **(extra or {})})
    lines = r.stderr.splitlines()
    a = lines.index('fs_variant_whole:')
    b = lines.index('setup_variant_0:', a)
    (B / f'{name}.s').write_text('\n'.join(lines[a + 1:b]) + '\n')
    return B / f'{name}.s'


def py(script, *args):
    return subprocess.run([sys.executable, str(R / script), *map(str, args)], capture_output=True, text=True, check=True).stdout


def out(text): print(text, end='' if text.endswith('\n') else '\n')


dis = {}
for f in ('branch', 'nobranch', 'ternary', 'inline_ternary', 'switch'):
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(R / f'{f}.frag'), '-o', str(B / f'{f}.spv')],
                   capture_output=True, check=True)
    d = subprocess.run(['spirv-dis', '--raw-id', '--no-color', str(B / f'{f}.spv')], capture_output=True, text=True, check=True).stdout
    dis[f] = d
    n = lambda s: sum(1 for l in d.splitlines() if s in l)
    print(f'{f}.frag: {len(d.splitlines())} lines of SPIR-V; OpSelectionMerge {n("OpSelectionMerge")}, OpBranchConditional '
          f'{n("OpBranchConditional")}, OpSwitch {n(" OpSwitch ")}, OpSelect {n(" OpSelect ")}, OpExtInst calls {n("= OpExtInst ")}')
print('== branch.frag, its function, as spirv-dis --raw-id prints it')
lines = dis['branch'].splitlines()
out('\n'.join(lines[next(i for i, l in enumerate(lines) if 'OpFunction ' in l):]))
print('== nobranch.frag, the import and the two calls')
out('\n'.join(l for l in dis['nobranch'].splitlines() if 'OpExtInst' in l))
print('== branch.frag, three lines as spirv-dis prints them without --raw-id')
named = subprocess.run(['spirv-dis', '--no-color', str(B / 'branch.spv')], capture_output=True, text=True, check=True).stdout
out('\n'.join(l for l in named.splitlines()
              if l.lstrip().startswith(('%uv = OpVariable', '%float_0_5 = ')) or 'OpFOrdLessThan' in l))

print('== the machine code (x86), counted: the whole fs_variant_whole function, then the shader\'s own part')
s = {f: machine(R / f'{f}.frag', f) for f in ('branch', 'nobranch', 'ternary')}
for f in s: out(py('mix.py', f, s[f]))
for f in s: out(py('part.py', f, s[f]))
print('== branch.frag\'s own part, whole')
out(''.join(py('part.py', 'branch', s['branch'], '--list').splitlines(True)[1:]))
print('== nobranch.frag\'s own part, whole')
out(''.join(py('part.py', 'nobranch', s['nobranch'], '--list').splitlines(True)[1:]))
own = lambda p: [l.split(None, 1)[0] for l in py('part.py', 'x', p, '--list').splitlines()[1:]]
a, b = own(s['branch']), own(s['ternary'])
print('ternary.frag against branch.frag, their own parts: the same instructions:', sorted(a) == sorted(b),
      '- in the same order:', a == b)
caps = tool('--file', R / 'branch.frag', '--headless', '--size', 64, 64, '--out', B / 'caps.png',
            env={'GALLIUM_DUMP_CPU': 'true'}).stdout
for c in ('avx512f', 'avx512vl'):
    if f'util_cpu_caps.has_{c} = 1' in caps: print(f'this CPU has {c} (lavapipe\'s own report, GALLIUM_DUMP_CPU=true)')
print('== branch.frag again, with lavapipe told the CPU has AVX but not AVX-512 (GALLIUM_OVERRIDE_CPU_CAPS=avx)')
avx = machine(R / 'branch.frag', 'avx', {'GALLIUM_OVERRIDE_CPU_CAPS': 'avx'})
out(py('mix.py', 'branch', avx))
out(py('part.py', 'branch', avx, '--list'))
print('== long_if.frag (Lesson 12\'s coherent.frag): each test of a mask register that a jump follows')
out(py('jumps.py', machine(R / 'long_if.frag', 'long')))

print('== the lesson\'s checks')
for f in ('nobranch', 'ternary', 'inline_ternary', 'switch', 'swapped', 'soft', 'fixed_size'):
    print(f'-- {f}.frag')
    r = tool('--file', R / f'{f}.frag', '--check', C / 'shader-specs' / 'lesson20.spec')
    out('\n'.join(l for l in (r.stdout + r.stderr).splitlines() if 'FAILED' in l or 'passing' in l))
    (B / '.frg_check.png').unlink(missing_ok=True)
print('== agree.frag: do the lanes of every subgroup agree on uv.x < 0.5, at the checks\' size?')
tool('--file', R / 'agree.frag', '--headless', '--size', 320, 200, '--frames', 1, '--out', B / 'agree.png')
px = Image.open(B / 'agree.png').convert('RGB').load()
print('pixels in a subgroup whose lanes disagree:', sum(1 for x in range(320) for y in range(200) if px[x, y][0] > 200), 'of 64000')

print('== what made these listings (another version of any of them may give other ids or other instructions)')
print(subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
print(subprocess.run(['spirv-dis', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
info = tool('--info')
out('\n'.join(l for l in (info.stdout + info.stderr).splitlines() if l.startswith(('device ', 'api version ', 'subgroup size '))))
vi = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True).stdout
print(next((l.strip() for l in vi.splitlines() if 'driverInfo' in l), 'vulkaninfo: no driverInfo line'))
cpu = subprocess.run(['powershell', '-NoProfile', '-Command', '(Get-CimInstance Win32_Processor).Name'],
                     capture_output=True, text=True).stdout.strip()
osname = subprocess.run(['powershell', '-NoProfile', '-Command', '(Get-CimInstance Win32_OperatingSystem).Caption'],
                        capture_output=True, text=True).stdout.strip()
print(f'the CPU: {cpu}; the system: {osname}')
for p in B.iterdir(): p.unlink()
B.rmdir()
