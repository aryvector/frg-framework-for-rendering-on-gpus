# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 69's hang measurement: the reference engine with RecordSetEvent recording nothing (the mutation
"09 set: nothing recorded" of mutations.py), its Lesson 69 tests run twice, each timed. The page quotes how the GPU
test ends the run (its FAILED line and reason) and how long each run took.
    python hang.py <your course folder> > hang.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); hang.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), lavapipe `llvmpipe (LLVM 21.1.7, 256 bits)` and
validation layer 1.4.357 (the Vulkan SDK's).
Built as mutations.py builds: the edited refimpl.cpp as the only source (src/Reference.cpp) of a copy of the course's
frg/, with the reference's headers, by `TestEngine.bat 69` (that first run only builds, and is not shown). Then
build\\FrgTests.exe runs as TestEngine.bat runs it, "FrgTests.exe -r=plain -ts=L69", with FRG_NO_RECORD=1, twice.
Run 1 is as the tests run. Layer 1.4.357 reports the wait for an event nothing set (VUID-vkCmdWaitEvents2-pEvents-03841)
at the submit, and the tests' messenger then stops the submit: nothing reaches the GPU. Run 2 mutes that one message
(VK_LAYER_MESSAGE_ID_FILTER, the layer's own setting), as a layer that does not check it would: the submit goes
through, and the wait waits for ever, which the test's five-second limit is there to end. Everything each run printed,
its standard error included, is copied below its first line; then its exit status and its wall-clock time (one run
each). A run still going after 120 s is stopped, and says so."""
import datetime, json, os, shutil, subprocess, sys, tempfile, time
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
SEARCH = 'noexcept { vkCmdSetEvent2(cb, e.Handle(), &info); }'
REPLACE = 'noexcept { (void)cb; (void)e; (void)info; }'
assert REF.count(SEARCH) == 1, 'the search string of "09 set: nothing recorded" is not in refimpl.cpp exactly once'
if os.environ.get('DRYRUN'):
    print('hang.py: the search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='hang69-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
(W / 'frg' / 'src' / 'Reference.cpp').write_text(REF.replace(SEARCH, REPLACE), encoding='utf-8')
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
b = subprocess.run(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '69'], cwd=W / 'frg', env=env, capture_output=True,
                   text=True, errors='replace', timeout=1800)
exe = W / 'frg' / 'build' / ('FrgTests.exe' if os.name == 'nt' else 'FrgTests')
if not exe.is_file():
    sys.exit('hang.py: TestEngine.bat 69 built no FrgTests.exe:\n' + b.stdout[-3000:])


def run(title, extra):
    start = time.monotonic()
    try:
        r = subprocess.run([str(exe), '-r=plain', '-ts=L69'], cwd=W / 'frg', stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, text=True, errors='replace', env={**env, **extra}, timeout=120)
        output, status = r.stdout, str(r.returncode)
    except subprocess.TimeoutExpired as e:
        output = e.stdout.decode(errors='replace') if isinstance(e.stdout, bytes) else (e.stdout or '')
        status = 'none: still running after 120 s, stopped'
    wall = time.monotonic() - start
    print(f'== {title}. Exit status: {status}.')
    print()
    print(output.rstrip('\n'))
    print()
    print(f'wall-clock time: {wall:.3f} s')
    print()


print('Lesson 69, the hang check: the reference engine with RecordSetEvent recording nothing (mutation "09 set: nothing')
print('recorded"), built by TestEngine.bat 69, run as: build\\FrgTests.exe -r=plain -ts=L69')
# Which validation layer the run has: the version in the layer's own manifest, the Vulkan SDK's.
layer = 'not found'
f = Path(os.environ.get('VULKAN_SDK', '')) / 'Bin' / 'VkLayer_khronos_validation.json'
if f.is_file(): layer = json.loads(f.read_text(encoding='utf-8'))['layer']['api_version'] + " (the Vulkan SDK's)"
print(f'({datetime.date.today():%d %B %Y}). The validation layer: {layer}.')
print()
run('Run 1, as the tests run', {})
run('Run 2, the one message muted: VK_LAYER_MESSAGE_ID_FILTER=VUID-vkCmdWaitEvents2-pEvents-03841',
    {'VK_LAYER_MESSAGE_ID_FILTER': 'VUID-vkCmdWaitEvents2-pEvents-03841'})
shutil.rmtree(W, ignore_errors=True)
