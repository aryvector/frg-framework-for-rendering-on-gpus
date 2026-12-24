"""Lesson 20's claims that make.py and turn/variants.py do not print:   python claims.py COURSE > claims.out
  1. Step 2: branch.frag's whole module as spirv-dis --raw-id prints it, so the page can say what each id is.
  2. Step 3's command block, typed line by line into a command prompt (cmd reading them as typed), from a folder laid
     out as the course's: what it writes (asm.txt with fs_variant_whole, out.png), and that the set lines stay set.
  3. Step 4: long_if.frag against Lesson 12's coherent.frag; and in long_if's machine code, the instructions around
     each jump and where each lands.
  4. Step 7's two commands for reading your own SPIR-V, typed as printed, with yours.frag the second answer.
  5. Steps 7 and 11: the two check commands, typed as printed, yours.frag the second answer.
Measured on Windows 11 with the Vulkan SDK 1.4.357 and Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits).
Every shadertool run has a console window of its own, hidden: lavapipe prints its machine code only when shadertool
has a console window of its own."""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image

C = Path(sys.argv[1]).resolve()
R = Path(__file__).resolve().parent
A = R.parent / 'shaders' / 'step-10.frag'
from wintools import bat_env
# The agent's environment sets NoDefaultCurrentDirectoryInExePath; a learner's prompt does not, and without it a
# command prompt finds shadertool.bat in the folder it is in.
ENV = {k: v for k, v in bat_env({'FRG_NO_RECORD': '1'}).items() if k.upper() != 'NODEFAULTCURRENTDIRECTORYINEXEPATH'}
HIDDEN = subprocess.STARTUPINFO()
HIDDEN.dwFlags |= subprocess.STARTF_USESHOWWINDOW         # wShowWindow stays 0, SW_HIDE
D = Path(tempfile.mkdtemp(prefix='frg20c-'))
W = D / 'course'; W.mkdir()
shutil.copy(C / ('shadertool.sh' if sys.platform == 'linux' else 'shadertool.bat'), W)
for d in ('shadertool', 'shader-specs'):
    subprocess.run(['cmd', '/c', 'mklink', '/J', str(W / d), str(C / d)], capture_output=True, check=True)


def typed(lines):
    """the lines typed into a command prompt in W; returns what the prompt printed, its echo of each line dropped"""
    prompt = ['cmd', '/q']
    if sys.platform == 'linux':   # the page's Linux block, in bash
        lines = lines.replace('shadertool.bat', './shadertool.sh').replace('%errorlevel%', '$?').replace('%GALLIVM_DEBUG%', '$GALLIVM_DEBUG')
        lines, prompt = re.sub(r'(?m)^set (\w+)=(.*)$', lambda m: f'export {m[1]}={m[2]}' if m[2] else f'unset {m[1]}', lines), ['bash']
    r = subprocess.run(prompt, input=lines + 'exit\n', cwd=W, capture_output=True, text=True, env=ENV,
                       startupinfo=HIDDEN, creationflags=subprocess.CREATE_NEW_CONSOLE)
    prompt = str(W) + '>'                              # with /q the prompt still shows, and output follows it
    lines = [l[len(prompt):] if l.startswith(prompt) else l for l in (r.stdout + r.stderr).splitlines()]
    return [l for l in lines if l.strip() and not l.startswith(('Microsoft Windows', '(c) Microsoft'))]


def machine(frag, name, extra=None):
    """fs_variant_whole's lines of one shader, through the course's shadertool.bat, written to D/name.s"""
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(frag), '--headless', '--size', '64', '64',
                        '--out', str(D / f'{name}.png')], cwd=D, capture_output=True, text=True,
                       env={**ENV, 'GALLIVM_DEBUG': 'asm', **({'MESA_SHADER_CACHE_DISABLE': 'true'} if extra is None else extra)},
                       startupinfo=HIDDEN, creationflags=subprocess.CREATE_NEW_CONSOLE)
    lines = r.stderr.splitlines()
    if 'fs_variant_whole:' not in lines: return None
    a = lines.index('fs_variant_whole:')
    (D / f'{name}.s').write_text('\n'.join(lines[a + 1:lines.index('setup_variant_0:', a)]) + '\n')
    return D / f'{name}.s'


def py(script, *args):
    return subprocess.run([sys.executable, str(R / script), *map(str, args)], capture_output=True, text=True, check=True).stdout


print('== 1. branch.frag, the whole module, spirv-dis --raw-id')
subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(R / 'branch.frag'), '-o', str(D / 'b.spv')],
               capture_output=True, check=True)
print(subprocess.run(['spirv-dis', '--raw-id', '--no-color', str(D / 'b.spv')], capture_output=True, text=True).stdout, end='')

print()
print("== 2. Step 3's command block typed into a command prompt, yours.frag = branch.frag, in a folder laid out as the course's")
shutil.copy(R / 'branch.frag', W / 'yours.frag')
block = ('set VK_LOADER_DRIVERS_SELECT=*lvp*\nset MESA_SHADER_CACHE_DISABLE=true\nset GALLIVM_DEBUG=asm\n'
         'shadertool.bat --file yours.frag --headless --size 64 64 > asm.txt 2>&1\n')
for l in typed(block + 'echo exit code %errorlevel%\necho afterwards in that prompt, GALLIVM_DEBUG is %GALLIVM_DEBUG%\n'):
    print(l)
t = (W / 'asm.txt').read_text(errors='replace').splitlines()
print(f"asm.txt: {len(t)} lines; lines that are exactly 'fs_variant_whole:': {t.count('fs_variant_whole:')}")
im = Image.open(W / 'out.png'); print('out.png:', im.size[0], 'by', im.size[1]); im.close()
(W / 'out.png').unlink(); (W / 'asm.txt').unlink()

print()
print("== 3. long_if.frag against Lesson 12's coherent.frag, comment lines dropped")
body = lambda p: [l for l in p.read_text().splitlines() if not l.startswith('//')]
print('the same, line for line' if body(R / 'long_if.frag') == body(R.parent.parent / '12' / 'renders' / 'coherent.frag') else 'DIFFERENT')
ins = []
for l in open(machine(R / 'long_if.frag', 'long')):
    m = re.match(r'\s*([0-9a-f]+):\t(\S+)\t?(.*)', l.rstrip('\n'))
    if m: ins.append((int(m.group(1), 16), m.group(2), m.group(3)))
at = {o: i for i, (o, _, _) in enumerate(ins)}
show = lambda k: f'{ins[k][0]:x} {ins[k][1]} {ins[k][2]}'
for i in range(len(ins) - 2):
    if not ins[i][1].startswith('kortest') or not ins[i + 1][1].startswith('j'): continue
    jo, jop, jarg = ins[i + 1]
    t = at[ins[i + 2][0] + int(jarg)]
    print(f'-- {jop} at {jo:x} lands on instruction {t} of {len(ins)}; from 2 before it to 10 after:')
    for k in range(t - 2, t + 11): print('   ', ('-> ' if k == t else '   ') + show(k))
    between = ins[min(t, at[jo]) + 1:max(t, at[jo])]
    print(f'    between the jump and where it lands: {len(between)} instructions, of them backward jumps (a loop): '
          f'{sum(1 for o, op, a in between if op.startswith("j") and a.lstrip("-").isdigit() and int(a) < 0)}')
    nxt = next(k for k in range(t, len(ins)) if ins[k][1].startswith('vcmp'))
    print(f'    the first compare at or after where it lands: instruction {nxt}, {show(nxt)}')

print()
print('== 3b. two more ifs: their jumps (kortest then a jump), and instructions written under a mask')
for f in ('twelve_steps', 'loop_of_two', 'branch'):
    s = machine(R / f'{f}.frag', f)
    j = py('jumps.py', s)
    print(f'-- {f}.frag: {j.count("then") // 2} jumps after a mask test; written{py("mix.py", f, s).split("; written")[1].rstrip()}')
    for l in j.splitlines(): print('   ' + l)
caps = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(R / 'branch.frag'), '--headless', '--size', '64', '64',
                       '--out', str(D / 'caps.png')], cwd=D, capture_output=True, text=True,
                      env={**ENV, 'GALLIUM_DUMP_CPU': 'true'}).stdout
if 'util_cpu_caps.has_avx512dq = 1' in caps: print("this CPU has avx512dq (lavapipe's own report, GALLIUM_DUMP_CPU=true)")

print()
print("== 3c. GALLIVM_DEBUG=asm with Mesa's shader cache left on, branch.frag drawn twice: as installed, then with a fresh cache folder")
(D / 'cache').mkdir()
for how, extra in (('as installed', {}), ('MESA_SHADER_CACHE_DIR set to a fresh folder', {'MESA_SHADER_CACHE_DIR': str(D / 'cache')})):
    for run in ('first', 'second'):
        print(f"{how}, the {run} run: lines that are exactly 'fs_variant_whole:': {0 if machine(R / 'branch.frag', 'c', extra) is None else 1}")
print(f"files in the fresh cache folder after both: {sum(1 for p in (D / 'cache').rglob('*') if p.is_file())}")
import json, os
lib = (Path('/usr/lib') if sys.platform == 'linux' else Path(os.environ['VK_DRIVER_FILES']).parent) / json.loads(Path(os.environ['VK_DRIVER_FILES']).read_text())['ICD']['library_path']
print(f"the driver {lib.name}: the name MESA_SHADER_CACHE appears in it {lib.read_bytes().count(b'MESA_SHADER_CACHE')} times, GALLIVM_DEBUG {lib.read_bytes().count(b'GALLIVM_DEBUG')} "
      "(Mesa reads its cache settings by that name; a build without the cache has none)")

print()
print("== 4. Step 7's two commands for reading your own SPIR-V, typed as printed, yours.frag = the second answer")
shutil.copy(A, W / 'yours.frag')
for l in typed('glslangValidator -V --target-env vulkan1.3 yours.frag -o yours.spv\necho exit code %errorlevel%\n'
               'spirv-dis --raw-id yours.spv\necho exit code %errorlevel%\n'):
    if l.startswith('exit code'): print(l)
    elif re.search('OpExtInst|OpSelectionMerge|OpBranchConditional', l): print('    ' + l.strip())

print()
print('== 5. the two check commands, typed as printed, yours.frag = the second answer')
for l in typed('shadertool.bat --file yours.frag --check shader-specs/lesson20.spec --verbose\n'
               'shadertool.bat --file yours.frag --check shader-specs/lesson20-size.spec --verbose\n'):
    if 'passing' in l or re.match(r'\s*(PASS|FAIL)', l): print(l)
for d in ('shadertool', 'shader-specs'):           # remove the junctions only, never what they point at
    (W / d).unlink() if (W / d).is_symlink() else (W / d).rmdir()
shutil.rmtree(D)
