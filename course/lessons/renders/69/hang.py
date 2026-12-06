# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 69's hang measurement: the reference engine with RecordSetEvent recording nothing (the mutation
"09 set: nothing recorded" of mutations.py), its Lesson 69 tests run twice, each timed. The page quotes how the GPU
test ends the run (its FAILED line and reason) and how long the whole run took.
    python3 hang.py COURSE > hang.out
Built as mutations.py builds (TestMain, TestCraft and Test69Events.cpp at -O0, refimpl.cpp as fastref's pieces), run as
"FrgTests -r=plain -ts=L69" with FRG_NO_RECORD=1. Run 1 is as the tests run. Layer 1.4.357 reports the wait for an event
nothing set (VUID-vkCmdWaitEvents2-pEvents-03841) at the submit, and the tests' messenger then stops the submit: nothing
reaches the GPU. Run 2 mutes that one message (VK_LAYER_MESSAGE_ID_FILTER, the layer's own setting), as a layer that
does not check it would: the submit goes through, and the wait waits for ever, which the test's five-second limit is
there to end. Everything each run printed, its standard error included, is copied below its first lines; then its exit
status and its times (wall clock, and the CPU time of the run's process). A run still going after 120 s is stopped,
and says so."""
import datetime, json, os, resource, shutil, subprocess, sys, tempfile, time
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path(os.environ.get('ENGINE_REFERENCE', 'MAINTAINERS/engine_reference'))
REF = (H / 'refimpl.cpp').read_text()
SEARCH = 'noexcept { vkCmdSetEvent2(cb, e.Handle(), &info); }'
REPLACE = 'noexcept { (void)cb; (void)e; (void)info; }'
assert REF.count(SEARCH) == 1, 'the search string of "09 set: nothing recorded" is not in refimpl.cpp exactly once'
if os.environ.get('DRYRUN'):
    print('hang.py: the search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
TESTS = []
for t in ('tests/TestMain.cpp', 'tests/TestCraft.cpp', 'tests/Test69Events.cpp'):
    o = W / (Path(t).stem + '.o')
    subprocess.run(['g++', *FLAGS, '-c', t, '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))
objs = fastref.objects(REF.replace(SEARCH, REPLACE), FLAGS, cwd=FRG)
exe = W / 'FrgTests'
subprocess.run(['g++', *TESTS, *objs, '-o', str(exe), *LIBS], cwd=FRG, check=True)

def run(title, extra):
    env = {**os.environ, 'FRG_NO_RECORD': '1', **extra}
    before = resource.getrusage(resource.RUSAGE_CHILDREN)
    start = time.monotonic()
    try:
        r = subprocess.run([str(exe), '-r=plain', '-ts=L69'], cwd=FRG, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                           text=True, env=env, timeout=120)
        output, status = r.stdout, str(r.returncode)
    except subprocess.TimeoutExpired as e:
        output = (e.stdout.decode() if isinstance(e.stdout, bytes) else (e.stdout or ''))
        status = 'none: still running after 120 s, stopped'
    wall = time.monotonic() - start
    after = resource.getrusage(resource.RUSAGE_CHILDREN)
    print(f'== {title}. Exit status: {status}.')
    print()
    print(output.rstrip('\n'))
    print()
    print(f'real\t{wall:.3f}s')
    print(f'user\t{after.ru_utime - before.ru_utime:.3f}s')
    print(f'sys\t{after.ru_stime - before.ru_stime:.3f}s')
    print()


print('Lesson 69, the hang check: the reference engine with RecordSetEvent recording nothing (mutation "09 set: nothing')
print('recorded"), built at -O0 with TestMain, TestCraft and Test69Events.cpp, run as: FrgTests -r=plain -ts=L69')
# Which validation layer the run has: the version in the layer's own manifest, in the folder the loader is given.
layer = 'not found in VK_LAYER_PATH'
for folder in os.environ.get('VK_LAYER_PATH', '').split(':'):
    for f in (Path(folder).glob('*.json') if folder else []):
        d = json.loads(f.read_text()).get('layer', {})
        if d.get('name') == 'VK_LAYER_KHRONOS_validation': layer = f"{d.get('api_version')} ({f})"
print(f'({datetime.date.today():%d %B %Y}). The validation layer: {layer}.')
print()
run('Run 1, as the tests run', {})
run('Run 2, the one message muted: VK_LAYER_MESSAGE_ID_FILTER=VUID-vkCmdWaitEvents2-pEvents-03841',
    {'VK_LAYER_MESSAGE_ID_FILTER': 'VUID-vkCmdWaitEvents2-pEvents-03841'})
shutil.rmtree(W)
