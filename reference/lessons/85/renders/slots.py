"""App B's calls to BindlessIndexAllocator over three frames (slots.cpp), run against the course's reference
framework, built as RunApps builds an app.
    python slots.py <your course folder> > slots.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools) and the Vulkan SDK 1.4.357. It reads the
maintainer's files (refapp.py and the reference framework), not in your copy, so it does not ship (renders/.noship)."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')   # the maintainer's tools: refapp
from refapp import framework, APP_FLAGS

HERE = os.path.dirname(os.path.abspath(__file__))
C = Path(sys.argv[1]).resolve()
SDK = os.environ['VULKAN_SDK']
c, code, msg = framework(C, lambda s: print(s, file=sys.stderr))
if code: sys.exit(msg)
W = tempfile.mkdtemp(prefix='slots-')
r = subprocess.run(['cl'] + APP_FLAGS + ['/DFRG_HAS_SHADERC=1', '/I', str(c / 'frg' / 'include'), '/I',
                    str(C / 'frg' / 'third_party'), '/I', SDK + '\\Include', os.path.join(HERE, 'slots.cpp'),
                    str(c / 'refimpl.obj'), '/Fe:' + os.path.join(W, 'slots.exe'), '/Fo:' + W + '\\', '/Fd:' + W + '\\',
                    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   cwd=W, capture_output=True, text=True, errors='replace')
if r.returncode: sys.exit(r.stdout + r.stderr)
env = {**os.environ, 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
p = subprocess.run([os.path.join(W, 'slots.exe')], capture_output=True, text=True, env=env)
sys.stdout.write(p.stdout + p.stderr)
shutil.rmtree(W, ignore_errors=True)
sys.exit(p.returncode)
