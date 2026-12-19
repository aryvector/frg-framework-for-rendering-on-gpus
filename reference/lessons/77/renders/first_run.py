"""Lesson 77: what the first run of each format's read costs beside the runs after it. The finished App A with two more
lines in Measure (made below: the clock around the first, untimed run, and one log line a format with that time and
every timed run's, in the order they ran), built and run three times with the reference framework, as RunApps runs it.
Run with nothing else running on the machine.
    python first_run.py <course folder> > first_run.out
It reads the maintainer's files (the answer, frgtools' refapp.py and unmark.py), not in your copy, so it does not ship
(renders/.noship). Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 (validation layer 1.4.357) and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')
d = f'{SCRATCH_DIR}/first77'
shutil.rmtree(d, ignore_errors=True)
sys.stdout.reconfigure(line_buffering=True)
subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/a', d], capture_output=True)
shutil.copy(f'{C}/Apps/77a/expected.spec', d)
p = f'{d}/Source/Gradients.cpp'
t = open(p, encoding='utf-8').read()


def swap(old, new):
    global t
    if t.count(old) != 1:
        sys.exit(f'first_run.py: the text to change is there {t.count(old)} times: {old[:50]}')
    t = t.replace(old, new)


swap('''        const VkBuffer sums = sums_->Handle();
''', '''        const VkBuffer sums = sums_->Handle();
        const Clock::time_point firstStart = Clock::now();
''')
swap('''        std::vector<double> times;
''', '''        const double firstMs = std::chrono::duration<double, std::milli>(Clock::now() - firstStart).count();
        std::vector<double> times;
''')
swap('''        std::sort(times.begin(), times.end());
''', '''        {
            std::string line = Text("the first run %.2f ms; the timed runs, in order:", firstMs);
            for (const double t : times) line += Text(" %.2f", t);
            LogInfo() << LogCategory() << kNames[k] << ": " << line << " ms" << End();
        }
        std::sort(times.begin(), times.end());
''')
open(p, 'w', encoding='utf-8', newline='').write(t)
with Lock(f'{SCRATCH_DIR}/app.lock'):
    code, text = refapp(d, ['--build-only'], C)
if code:
    sys.exit(f'the app did not build\n{text}')
print(f'{os.cpu_count()} logical processors')
for run in (1, 2, 3):
    print(f'== run {run} of the app')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        r = subprocess.run([f'{d}/Build/app.exe', '--output_folder', f'{d}/Output/run{run}'],
                           capture_output=True, text=True, errors='replace')
    print(f'exit: {r.returncode}')
    for line in (r.stdout + r.stderr).splitlines():
        if 'the first run' in line:
            line = re.sub(r'^[0-9:.]* +INFO +[A-Za-z]+ +', '', line)
            print(re.sub(r' +[A-Za-z]+\.cpp:[0-9]+$', '', line))
shutil.rmtree(d, ignore_errors=True)
