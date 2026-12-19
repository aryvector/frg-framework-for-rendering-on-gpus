"""Lesson 36's measurements: measure36.cpp (its header says what it measures) built against the reference engine, with
the tests' own TestMain.cpp and TestCraft.cpp, as TestEngine.bat builds the tests, and run; then built three times
more against the engine with one of the frame's barriers changed, each run showing only its frames, and the first of
those once more, going on after each failure. Every validation message, whole, goes to make.messages.txt beside
make.out (layerids.hpp), under the run's heading.
    python make.py COURSE > make.out      (maintainer's: reads the bundle's engine_reference; does not ship)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device; every surface is a
320 x 240 window's, as the tests make theirs. Built with cl and TestEngine.bat's flags, shaderc linked as TestEngine.bat
links it; the course's headers with the reference's over them. The test side is compiled once; each changed engine
is compiled again and linked with it."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
R = Path(__file__).resolve().parent; C = Path(sys.argv[1]); H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']; F = C / 'frg'
B = Path(tempfile.mkdtemp(prefix='make36-'))
shutil.copytree(F / 'include', B / 'include')
shutil.copytree(H / 'include', B / 'include', dirs_exist_ok=True)
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
CL = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
      '/external:I', str(F / 'third_party'), '/external:W0', '/DFRG_HAS_SHADERC=1',
      '/I', str(B / 'include'), '/I', str(F / 'third_party'), '/I', str(F / 'tests'), '/I', str(R), '/I', SDK + '\\Include']
MESSAGES = R / 'make.messages.txt'
MESSAGES.write_text('', encoding='utf-8')
ENV = {**os.environ, 'FRG_NO_RECORD': '1', 'FRG_M36_MESSAGES': str(MESSAGES)}


def cl(args, cwd):
    r = subprocess.run(CL + args, cwd=cwd, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.exit('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:4000])


cl(['/c', str(F / 'tests' / 'TestMain.cpp'), str(F / 'tests' / 'TestCraft.cpp'), str(R / 'measure36.cpp')], B)


def build(text):
    """B/w/m.exe: the test side, and the engine in `text`."""
    w = B / 'w'
    shutil.rmtree(w, ignore_errors=True); w.mkdir()
    (w / 'refimpl.cpp').write_text(text, encoding='utf-8')
    cl([str(w / 'refimpl.cpp'), str(B / 'TestMain.obj'), str(B / 'TestCraft.obj'), str(B / 'measure36.obj'), '/Fe:m.exe',
        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'], w)
    return w / 'm.exe'


def note(heading):
    with open(MESSAGES, 'a', encoding='utf-8') as f: f.write(f'== {heading}\n')


def run(exe, env, limit):
    """What the program printed, and whether it was stopped after `limit` seconds."""
    p = subprocess.Popen([str(exe), '-r=plain'], cwd=exe.parent, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                         text=True, errors='replace', env=env)
    try:
        out, _ = p.communicate(timeout=limit); return out, False, p.returncode
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)
        out, _ = p.communicate(); return out, True, p.returncode


def show(out):   # the measurement's lines, not the test summary
    for line in out.splitlines():
        if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line): print(line, flush=True)


note('the reference as it is')
show(run(build(REF), ENV, 300)[0])


def variant(label, old, new, goon=False):
    assert REF.count(old) == 1, old
    exe = build(REF.replace(old, new))
    note(label + (', going on' if goon else ''))
    env = {**ENV, 'FRG_M36_LABEL': label}
    if not goon:
        show(run(exe, env, 300)[0]); return
    out, stopped, code = run(exe, {**env, 'FRG_M36_GOON': '1'}, 60)
    for line in out.splitlines():
        if re.match(r'^(==|  frame|    layer:|    the specification|      [A-Za-z])', line): print(line, flush=True)
    crash = re.search(r'^\s*CRASHED .*\n\s*(\S.*)$', out, re.M)   # the test runner's report of a crash, and its signal
    if stopped: print('  (nothing more: make.py stopped the program after 60 s)', flush=True)
    elif crash: print(f'  (the program crashed there: {crash.group(1).strip()}, as the test runner reports it)', flush=True)
    elif code: print(f'  (the program ended by itself, exit code 0x{code & 0xFFFFFFFF:08X})', flush=True)


variant("colour barrier's source half NONE", '    b[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;', '')
variant("depth barrier's source half NONE",
        '        b[1].srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;\n'
        '        b[1].srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;', '')
variant("present barrier's destination NONE",
        'case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;',
        'case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR: m.dstStage = VK_PIPELINE_STAGE_2_NONE;')
variant("colour barrier's source half NONE", '    b[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;', '', goon=True)
shutil.rmtree(B, ignore_errors=True)
