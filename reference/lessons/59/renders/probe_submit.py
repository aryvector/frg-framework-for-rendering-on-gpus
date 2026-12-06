"""Lesson 59: what Submit returns, under the tests' kit (StopReportedCalls), for a submission with a signalled fence.
A scratch copy of Test59Lifecycle.cpp prints the error's code and detail; the unchanged reference."""
import os, subprocess, sys, tempfile, shutil
from pathlib import Path
sys.path.insert(0, '/tmp/bundle/lessonkit'); import fastref
C = Path('/home/you/gpud-course'); H = Path('/tmp/bundle/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
src = (V / 'tests' / 'Test59Lifecycle.cpp').read_text()
old = '    REQUIRE_FALSE_MESSAGE(sent, "a submission with a signalled fence succeeded");\n'
assert src.count(old) == 1
new = old + '    std::fprintf(stderr, "PROBE code %s | %s\\n", std::string(FRG::Core::NameOf(sent.GetError().Code())).c_str(), sent.GetError().Detail().c_str());\n'
(W / 'T.cpp').write_text('#include <cstdio>\n' + src.replace(old, new))
O = []
for t, path in (('TestMain', 'tests/TestMain.cpp'), ('TestCraft', 'tests/TestCraft.cpp'), ('T', str(W / 'T.cpp'))):
    r = subprocess.run(['g++', *FLAGS, '-c', path, '-o', str(W / f'{t}.o')], cwd=V, capture_output=True, text=True)
    if r.returncode: print(r.stderr[-3000:]); sys.exit(1)
    O.append(str(W / f'{t}.o'))
subprocess.run(['g++', *O, *fastref.objects(REF, FLAGS, cwd=V), '-o', str(W / 't'), '-lshaderc', '-pthread', '-lvulkan'], cwd=V, check=True)
r = subprocess.run([str(W / 't'), '-r=plain', '-tc=A submission that fails says so once*'], cwd=V, capture_output=True, text=True, timeout=120, env={**os.environ, 'FRG_NO_RECORD': '1'})
print('\n'.join(l for l in (r.stdout + r.stderr).splitlines() if 'PROBE' in l or 'passing' in l or 'FAILED' in l), f'(exit {r.returncode})')
shutil.rmtree(W)
