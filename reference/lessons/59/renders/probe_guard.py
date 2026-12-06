"""Lesson 59, mutation '17 timeline: Signal never calls Vulkan': runs the one test that hangs, with the course's test file
and with a scratch copy whose release guard signals 10 (the value the wait needs) in place of 1000; and the copy against
the unchanged reference. Prints what each run printed (unbuffered), or that it was stopped after 30 s."""
import os, subprocess, sys, tempfile, shutil
from pathlib import Path
sys.path.insert(0, '/tmp/bundle/lessonkit'); import fastref
C = Path('/home/you/gpud-course'); H = Path('/tmp/bundle/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
a, b = 'FRG_CHECK(vkSignalSemaphore(device_, &si)); return {};', 'return {};'
assert REF.count(a) == 1
W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
src = (V / 'tests' / 'Test59Lifecycle.cpp').read_text()
old = 'si.semaphore = s; si.value = 1000u;'
old = '''        struct Release final {
            VkDevice d; VkSemaphore s;
            ~Release() { VkSemaphoreSignalInfo si{}; si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO; si.semaphore = s; si.value = 1000u;
                         vkSignalSemaphore(d, &si); vkDeviceWaitIdle(d); }
        } release{kit->gpu.device.Handle(), timeline->Handle()};'''
assert src.count(old) == 1
NEW = '''        struct Release final {
            VkDevice d; VkSemaphore s;
            ~Release() { uint64_t v = 0; vkGetSemaphoreCounterValue(d, s, &v);
                         if (v < 10u) { VkSemaphoreSignalInfo si{}; si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO; si.semaphore = s; si.value = 10u;
                                        vkSignalSemaphore(d, &si); }
                         vkDeviceWaitIdle(d); }
        } release{kit->gpu.device.Handle(), timeline->Handle()};'''
(W / 'Test59Fixed.cpp').write_text(src.replace(old, NEW)); print(NEW)
O = {}
for t, path in (('TestMain', 'tests/TestMain.cpp'), ('TestCraft', 'tests/TestCraft.cpp'), ('T59', 'tests/Test59Lifecycle.cpp'), ('T59fixed', str(W / 'Test59Fixed.cpp'))):
    subprocess.run(['g++', *FLAGS, '-c', path, '-o', str(W / f'{t}.o')], cwd=V, check=True); O[t] = str(W / f'{t}.o')
def link(name, t59, text):
    objs = fastref.objects(text, FLAGS, cwd=V)
    subprocess.run(['g++', O['TestMain'], O['TestCraft'], O[t59], *objs, '-o', str(W / name), '-lshaderc', '-pthread', '-lvulkan'], cwd=V, check=True)
    return str(W / name)
runs = [('course test, mutated', link('a', 'T59', REF.replace(a, b))),
        ('release at 10, mutated', link('b', 'T59fixed', REF.replace(a, b))),
        ('release at 10, unchanged reference', link('c', 'T59fixed', REF))]
LOG = Path(os.environ['LOGF'])
r = subprocess.run(['timeout', '20', runs[0][1], '-r=plain', '-tc=A GPU wait holds work back*'], cwd=V, capture_output=True, text=True,
                   env={**os.environ, 'FRG_NO_RECORD': '1', 'VK_LAYER_DEBUG_ACTION': 'VK_DBG_LAYER_ACTION_LOG_MSG', 'VK_LAYER_LOG_FILENAME': str(LOG)})
print('==== course test, mutated, layer log to a file: exit', r.returncode, '(124 = stopped by timeout 20)')
print(LOG.read_text() if LOG.exists() else '(no layer log)', flush=True)
print('==== whole Test59 suite, release fixed, unchanged reference', flush=True)
r = subprocess.run([runs[2][1], '-r=plain'], cwd=V, capture_output=True, text=True, env={**os.environ, 'FRG_NO_RECORD': '1'}, timeout=300)
print('\n'.join(l for l in r.stdout.splitlines() if 'passing' in l or 'FAILED' in l or 'CRASHED' in l), f'(exit {r.returncode})')
for label, exe in runs:
    print(f'==== {label}', flush=True)
    try:
        r = subprocess.run(['stdbuf', '-o0', '-e0', exe, '-r=plain', '-tc=A GPU wait holds work back*'], cwd=V, capture_output=True, text=True, timeout=30,
                           env={**os.environ, 'FRG_NO_RECORD': '1'})
        print(r.stdout + r.stderr, f'(exit {r.returncode})', flush=True)
    except subprocess.TimeoutExpired as e:
        out = (e.stdout or b'').decode() if isinstance(e.stdout, bytes) else (e.stdout or '')
        print(out, '\n(stopped after 30 s: still running)', flush=True)
shutil.rmtree(W)
