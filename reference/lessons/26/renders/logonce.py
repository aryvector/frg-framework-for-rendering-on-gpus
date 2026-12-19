"""Lesson 26, Step 19: the Error records one failure leaves through Image::Create. Lesson 15's logonce.cpp
(lessons/15/renders/logonce.cpp) forces each failure and counts; it is built against the reference engine as it is, then
with Create logging the failed allocation's error again, the mistake Step 19's rule names. Only its image case runs here.
    python logonce.py COURSE > logonce.out      (maintainer's: reads the bundle's engine_reference; does not ship)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`. Built with cl and TestEngine.bat's flags, shaderc linked as TestEngine.bat links it;
the course's headers with the reference's over them, as the mutation scripts set them."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
D = Path(__file__).resolve().parent; C = Path(sys.argv[1]); H = Path(f'{REF_DIR}/engine_reference')
SRC = D.parents[1] / '15' / 'renders' / 'logonce.cpp'
SDK = os.environ['VULKAN_SDK']
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', str(C / 'frg' / 'third_party'), '/external:W0', '/DFRG_HAS_SHADERC=1']
B = Path(tempfile.mkdtemp(prefix='logonce26-'))


def build(w, refimpl):
    """w/logonce.exe from logonce.cpp and refimpl, with the course's headers and the bundle's over them."""
    shutil.copytree(C / 'frg' / 'include', w / 'include')
    shutil.copytree(H / 'include', w / 'include', dirs_exist_ok=True)
    (w / 'refimpl.cpp').write_text(refimpl, encoding='utf-8')
    r = subprocess.run(['cl'] + FLAGS + ['/I', str(w / 'include'), '/I', str(C / 'frg' / 'third_party'),
                        '/I', SDK + '\\Include', str(SRC), str(w / 'refimpl.cpp'), '/Fe:logonce.exe',
                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                       cwd=w, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.stderr.write('\n'.join(l for l in r.stdout.splitlines() if 'error' in l)[:4000]); sys.exit(1)


def run(w):
    r = subprocess.run([str(w / 'logonce.exe'), 'image'], capture_output=True, text=True, errors='replace')
    print(r.stdout, end='', flush=True)
    if r.returncode: sys.exit(f'logonce.exe exited {r.returncode}: {r.stderr}')


ref = (H / 'refimpl.cpp').read_text(encoding='utf-8')
w = B / 'as-is'; w.mkdir(); build(w, ref)
print('== the reference engine as it is', flush=True); run(w)
old = '    if (!a) return std::move(a).GetError().Context("allocating the image\'s memory");   // Allocate has logged it: a frame, not a second record\n'
assert ref.count(old) == 1
w = B / 'again'; w.mkdir(); build(w, ref.replace(old, '    if (!a) return fail(a.GetError());\n'))
print("== with Image::Create logging the failed allocation's error again", flush=True); run(w)
shutil.rmtree(B, ignore_errors=True)
