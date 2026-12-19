"""Lesson 36, Step 18: recreate36.cpp (three frames, Recreate(96 x 72), three frames, as the Recreate test runs them)
built against the reference engine as it is, then with Recreate's wait for the device taken out; each run under the
validation layer, whose version, as the loader reports it, is printed first.
    python recreate.py COURSE > recreate.out      (maintainer's: reads the bundle's engine_reference; does not ship)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; the surface is a 320 x 240 window's, as the
tests make theirs. Built with cl and TestEngine.bat's flags, as make.py builds."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
R = Path(__file__).resolve().parent; C = Path(sys.argv[1]); H = Path(f'{REF_DIR}/engine_reference')
SDK = os.environ['VULKAN_SDK']; F = C / 'frg'
B = Path(tempfile.mkdtemp(prefix='recreate36-'))
shutil.copytree(F / 'include', B / 'include')
shutil.copytree(H / 'include', B / 'include', dirs_exist_ok=True)
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
CL = ['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
      '/external:I', str(F / 'third_party'), '/external:W0', '/DFRG_HAS_SHADERC=1',
      '/I', str(B / 'include'), '/I', str(F / 'third_party'), '/I', str(F / 'tests'), '/I', str(R), '/I', SDK + '\\Include']


def cl(args, cwd):
    r = subprocess.run(CL + args, cwd=cwd, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.exit('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:4000])


def build_and_run(text, label=None):
    w = B / 'w'
    shutil.rmtree(w, ignore_errors=True); w.mkdir()
    (w / 'refimpl.cpp').write_text(text, encoding='utf-8')
    cl([str(w / 'refimpl.cpp'), str(B / 'TestMain.obj'), str(B / 'TestCraft.obj'), str(B / 'recreate36.obj'), '/Fe:m.exe',
        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'], w)
    env = {**os.environ, 'FRG_NO_RECORD': '1'}
    if label: env['FRG_R36_LABEL'] = label
    out = subprocess.run([str(w / 'm.exe'), '-r=plain'], cwd=w, capture_output=True, text=True, errors='replace',
                         env=env, timeout=300)
    for line in (out.stdout + out.stderr).splitlines():
        if re.match(r'^(==|  )', line) and not re.match(r'^  (ok|[0-9]+ of)', line): print(line, flush=True)


info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
found = re.search(r'VK_LAYER_KHRONOS_validation\s.*?(\d+\.\d+\.\d+)\s+version', info)
print(f'== the validation layer: {found.group(1) if found else "not found"}, as the loader here finds it', flush=True)
cl(['/c', str(F / 'tests' / 'TestMain.cpp'), str(F / 'tests' / 'TestCraft.cpp'), str(R / 'recreate36.cpp')], B)
build_and_run(REF)
old = 'Result<void> Swapchain::Recreate(VkExtent2D newExtent) {\n    if (auto w = device_->WaitIdle(); !w) return w.GetError();\n'
assert REF.count(old) == 1
build_and_run(REF.replace(old, 'Result<void> Swapchain::Recreate(VkExtent2D newExtent) {\n'), 'Recreate without its WaitIdle')
shutil.rmtree(B, ignore_errors=True)
