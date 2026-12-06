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
            ~Release() { VkSemaphoreSignalInfo si{}; si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO; si.semaphore = s; si.value = 1000u;
                         uint64_t v = 0; VkResult g = vkGetSemaphoreCounterValue(d, s, &v);
                         std::fprintf(stderr, "PROBE before: read %d, value %llu\\n", int(g), (unsigned long long)v);
                         const VkResult r = vkSignalSemaphore(d, &si);
                         g = vkGetSemaphoreCounterValue(d, s, &v);
                         std::fprintf(stderr, "PROBE vkSignalSemaphore(1000): %d; then read %d, value %llu\\n", int(r), int(g), (unsigned long long)v);
                         vkDeviceWaitIdle(d); }
        } release{kit->gpu.device.Handle(), timeline->Handle()};'''
(W / 'Test59Fixed.cpp').write_text(src.replace(old, NEW).replace('#include', '#include <cstdio>\n#include', 1)); print(NEW)
O = {}
for t, path in (('TestMain', 'tests/TestMain.cpp'), ('TestCraft', 'tests/TestCraft.cpp'), ('T59', 'tests/Test59Lifecycle.cpp'), ('T59fixed', str(W / 'Test59Fixed.cpp'))):
    subprocess.run(['g++', *FLAGS, '-c', path, '-o', str(W / f'{t}.o')], cwd=V, check=True); O[t] = str(W / f'{t}.o')
def link(name, t59, text):
    objs = fastref.objects(text, FLAGS, cwd=V)
    subprocess.run(['g++', O['TestMain'], O['TestCraft'], O[t59], *objs, '-o', str(W / name), '-lshaderc', '-pthread', '-lvulkan'], cwd=V, check=True)
    return str(W / name)
exe = link('p', 'T59fixed', REF.replace(a, b))
r = subprocess.run(['timeout', '20', 'stdbuf', '-o0', '-e0', exe, '-r=plain', '-tc=A GPU wait holds work back*'], cwd=V, capture_output=True, text=True, env={**os.environ, 'FRG_NO_RECORD': '1'})
print('exit', r.returncode, '(124 = stopped by timeout 20)'); print('\n'.join(l for l in (r.stdout + r.stderr).splitlines() if 'PROBE' in l))
shutil.rmtree(W)
