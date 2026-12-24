"""Records the lessons' runs on Linux, beside the Windows recordings the pages already have:

    python3 maintainer/tools/linux/record.py [-j N] [--real-gpu] [--sims | --programs] LESSON... | all

  renders/X.out           renders/X.linux.out: the output of the same program (X.py, or what LISTED says)
  sim/                    sim.linux/: the lesson's step-by-step run

lesson.py shows a Linux recording on the page only where it differs from the Windows one. Run it in a scratch copy of the
repo (several programs write beside themselves), after `source maintainer/env.sh` there, with DISPLAY naming a hidden X
display (Xvfb): some programs open windows. Then copy the *.linux.out files and sim.linux/ to the repo. Programs run on
lavapipe, as env.sh sets it; --real-gpu takes the machine's own driver instead (76's and 79's pages are written from an AMD card's). Mesa's
shader cache is off (Mesa has none on Windows), so a first compile is timed as one; lessons 20 and 47 are about that cache. Timings
are only worth keeping from a run with -j 1 on a quiet machine.
`record.py --selftest` checks the path cleaning."""
import json, os, re, shutil, signal, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
LESSONS, KIT, COURSE = REPO / 'reference/lessons', REPO / 'reference/lessonkit', REPO / 'course'
APPS = REPO / 'reference/reference_apps'
SDK = os.environ.get('VULKAN_SDK', '/usr')
# Recordings whose program has another name, or wants arguments or a variable: lesson/recording: program, arguments, variables.
LISTED = {f'{n}/make': (f'measure{n}.py', [COURSE], {}) for n in (27, 28, 29, 33, 34, 35, 38, 39, 40, 43, 44)}
LISTED |= {f'{n}/make': ('make.py', [APPS / f'lesson{n}'], {}) for n in (120, 121, 122)}
LISTED |= {f'{n}/make': ('make.py', [COURSE, LESSONS / f'{n}/renders/shaders'], {}) for n in (152, 154)}
LISTED |= {f'{n}/{o}': ('make.py', [], {'STOP': '1'}) for n, o in
           ((59, 'make_stop'), (84, 'stop'), (89, 'stop'), (99, 'stop'), (119, 'make_stop'), (123, 'make_stop'))}
LISTED |= {'46/make': ('measure46.py', [COURSE], {}), '46/gpu': ('make.py', [COURSE], {}), '102/figures': ('check_figures.py', [], {}), '108/probes': ('probes.py', [], {}),
           '113/narrow': ('judged.py', [COURSE, 'narrow-MyTests.cpp', 'judge'], {}),
           '90/appvariants': ('appvariants.py', [COURSE, 'a', 'b'], {}),
           '91/cone_round': ('cone_round.py', [COURSE, LESSONS / '91/answer/src/MeshShading/Meshlets.cpp'], {}),
           '98/used98': ('used98.py', [COURSE], {'USED98_SOURCES': ' '.join(str(LESSONS / f) for f in (
               '98/answer/src/FrameGraph/FramePlan.cpp', '65/answer/src/FrameGraph/RenderGraph.cpp', '94/answer/src/FrameGraph/RenderTargets.cpp'))}),
           '147/make-heuristic': ('make.py', [COURSE], {'HEURISTIC': '1'})}
LISTED |= {f'{n}/make': ('make.py', [COURSE, REPO / 'work/s' / n], {}) for n in ('07', '09')}   # the pictures go there
LISTED |= {f'{n}/mutations': ('mutations.py', [COURSE, REPO / 'reference/engine_reference'], {}) for n in ('91', '106', '124', '133')}
LISTED |= {'28/claims': ('claims.py', [COURSE], {}), '93/zero': ('zero.py', [COURSE, LESSONS / '93/answer/src/GpuDriven/DrawGeneration.cpp'], {}), '130/kept': ('kept.py', [COURSE, REPO / 'work/s/130/kept'], {})}
# Not run here: these read the page's own pictures or use no GPU; Windows' compilers (gcc.out has GCC's words); a limit Linux never meets.
SKIP = {'103/greencells', '103/wirepixels', '137/shaded', '142/bars', '154/means', '153/train153', '90/amd90', '05/compilers', '10/claims', '21/switch', '22/switch', '66/switch', '26/memorybarrier', '120/a09long'}
UNNAMED = {'01/mutations', '22/mutations'}   # the page gives their counts without naming the file
# Mistakes that race, run again by appvariants.py: recording: the runs, each of these names, and a heading above each run
AGAIN = {'64/races': ([['a03-atomic-by-every-invocation', 'b05-no-barrier-end-of-pass', 'b06-no-barrier-after-counts',
                        'b08-own-subgroup-only', 'b09-count-at-invocation-index', 'b19-no-barriers-picture']] * 2, ''),
         '83/races': ([['a01-first-instance-zero']] * 3 + [['a02-list-from-zero']] * 3, ''),
         '85/appvariants': ([['b25-no-frames-in-flight', 'b27-reused-in-place', 'a05-slot-as-first-instance']] * 2, ''),
         '86/appvariants': ([['a20-no-barrier-in-tree', 'a22-barrier-inside-if', 'a25-no-first-barrier']] * 2,
                            '==== (the three mistakes of the shared memory, run again)\n')}
TOOLS = 'shadertool|RunApps|RunProject|TestEngine|VerifyLinux|FixIt|JudgeTests|GetNewLessons|CheckSetup|Review'


def clean(text):
    """A recording without this machine's folders, its commands as a learner on Linux types them."""
    repo = re.escape(str(REPO))
    for a, b in ((repo + r'/work/(?:scratch|t|s)/(?:\d+\w*/)?', '/tmp/'), (repo + r'/course', '/home/you/frg/course'),
                 (re.escape(SDK) + r'/Include', '/usr/include'), (re.escape(SDK) + r'/share', '/usr/share'), (re.escape(SDK) + r'/Lib', '/usr/lib'),
                 (re.escape(SDK) + r'/Bin/VkLayer', '/usr/share/vulkan/explicit_layer.d/VkLayer'),
                 (r'(layer.* from )' + re.escape(SDK) + '/Bin', r'\1/usr/share/vulkan/explicit_layer.d'), (repo, '/home/you/frg'),
                 (rf'\b({TOOLS})\.bat\b', r'\1.sh'), (r'\bApps\\(\w+)\\Build\\app\.exe', r'Apps/\1/Build/app'),
                 (r'\bBuild[\\/](\w+)\.exe\b', r'Build/\1'),
                 (r'(?m)^WARNING: radv is not a conformant Vulkan implementation, testing use only\.\n', '')):
        text = re.sub(a, b, text)
    return re.sub(re.escape(str(Path.home())), '/home/you', text)


def run(cmd, cwd, out, err, env):
    """cmd's exit code; its output goes to out, and is cleaned there. A program that hangs is stopped after 40 minutes."""
    env = {k: v for k, v in {**os.environ, **env}.items() if v is not None}
    with open(out, 'wb') as o, open(err, 'wb') as e:
        p = subprocess.Popen(['nice', '-n', '10', sys.executable, *map(str, cmd)], cwd=cwd, stdin=subprocess.DEVNULL, stdout=o,
                             stderr=e, env=env, start_new_session=True)
        try: code = p.wait(2400)
        except subprocess.TimeoutExpired: os.killpg(p.pid, signal.SIGKILL); code = 'stopped'
    out.write_text(clean(out.read_text(errors='replace')))
    return code


def programs(lesson):
    """(recording, program, arguments, variables) for each renders/*.out the page shows or names and a program makes."""
    page = (LESSONS / lesson / 'lesson.md').read_text()
    for out in sorted((LESSONS / lesson / 'renders').glob('*.out')):
        if out.name.endswith('.linux.out') or f'{lesson}/{out.stem}' in SKIP: continue
        if f'{lesson}/{out.stem}' not in UNNAMED and not re.search(rf'(?<![\w-]){re.escape(out.name)}\b', page): continue
        name = out.stem
        if f'{lesson}/{name}' in LISTED: yield name, *LISTED[f'{lesson}/{name}']; continue
        program = out.with_suffix('.py')
        if program.exists():   # its first lines say how it is started
            head = re.search(rf'python3? {re.escape(program.name)}([^>\n]*)>', program.read_text())
            yield name, program.name, [COURSE] if head and re.search('course', head.group(1), re.I) else [], {}


def record(lesson, sims, progs, gpu):
    d = LESSONS / lesson; T = REPO / 'work/s' / lesson; T.mkdir(parents=True, exist_ok=True)
    env = {'FRG_SCRATCH': str(T), 'TMPDIR': str(T), **({} if lesson in ('20', '47') else {'MESA_SHADER_CACHE_DISABLE': 'true'}), **({'VK_DRIVER_FILES': None} if gpu else {})}
    if progs:
        own = {p: p.read_bytes() for p in (d / 'renders').glob('*.out') if not p.name.endswith('.linux.out')}
        for name, program, args, more in programs(lesson):
            t = time.time(); err = T / f'{name}.err'
            code = run([program, *args], d / 'renders', d / f'renders/{name}.linux.out', err, {**env, **more})
            if name == 'make' and (d / 'renders/words.out').exists(): (d / 'renders/words.linux.out').write_text(clean(err.read_text(errors='replace')))
            print(f'{lesson}/{name}: exit code {code}, {time.time() - t:.0f} s' + (f', see {err}' if code else ''), flush=True)
        for key, (runs, heading) in AGAIN.items():
            if not key.startswith(lesson + '/'): continue
            out = d / f'renders/{key[3:]}.linux.out'; text = out.read_text() if key.endswith('/appvariants') else ''
            for names in runs:
                run(['appvariants.py', COURSE, *names], d / 'renders', T / 'again.out', T / 'again.err', env)
                text += heading + (T / 'again.out').read_text()
            out.write_text(text); print(f'{key}: {len(runs)} more runs', flush=True)
        for p, before in own.items():   # a recording a program writes itself, under the Windows one's name
            if p.read_bytes() != before:
                p.with_suffix('.linux.out').write_text(clean(p.read_text(errors='replace'))); p.write_bytes(before)
    if sims:
        out = T / 'sim'; shutil.rmtree(out, ignore_errors=True); out.mkdir(); n = str(int(lesson))
        if (d / 'answer/a').is_dir(): cmd = ['appsim.py', COURSE, n, d / 'answer', out]
        elif (d / 'answer/MyTests.cpp').exists(): cmd = ['simulate_judge.py', COURSE, n, d / 'answer/MyTests.cpp', out]
        elif (d / 'answer').is_dir(): cmd = ['simulate.py', 'run', COURSE, n, d / 'answer', out]
        else: shutil.copytree(d / 'shaders', T / 'shaders', dirs_exist_ok=True); cmd = ['shadersim.py', COURSE, n, T]
        t = time.time(); code = run(cmd, KIT, T / 'sim.log', T / 'sim.err', env)
        steps = lambda p: {k: (v.get('passing'), v.get('total')) for k, v in json.loads(p.read_text()).items() if k != 'upto' and isinstance(v, dict)}
        try: same = 'the same steps pass as on Windows' if steps(out / 'summary.json') == steps(d / 'sim/summary.json') else 'STEPS DIFFER FROM WINDOWS'
        except (OSError, ValueError) as e: same = f'NO SUMMARY ({e})'
        keep = d / 'sim.linux'; shutil.rmtree(keep, ignore_errors=True); keep.mkdir()
        for f in out.iterdir():   # what lesson.py reads
            if re.fullmatch(r'step-\d+[a-z_]*\.txt|final[\w-]*\.txt|summary\.json', f.name) and (d / 'sim' / f.name).exists():
                (keep / f.name).write_text(clean(f.read_text(errors='replace')))
        print(f'{lesson} steps: exit code {code}, {time.time() - t:.0f} s, {same}', flush=True)


def selftest():
    for a, b in ((f'{REPO}/course/frg/src/a.cpp:3', '/home/you/frg/course/frg/src/a.cpp:3'), (f'{REPO}/work/s/37/x.png', '/tmp/x.png'),
                 (r'> shadertool.bat --info', '> shadertool.sh --info'), (r'Apps\112a\Build\app.exe --frames 3', 'Apps/112a/Build/app --frames 3'),
                 (f'{Path.home()}/x', '/home/you/x'), ('Clear: Build/app.exe --frames 3', 'Clear: Build/app --frames 3')):
        assert clean(a) == b, (a, clean(a))
    print('ok')


if __name__ == '__main__':
    a = sys.argv[1:]
    if a == ['--selftest']: selftest(); sys.exit()
    if (REPO / '.git').exists(): sys.exit('record.py: run it in a scratch copy of the repo, not in the repo itself.')
    jobs = 2
    if '-j' in a: i = a.index('-j'); jobs = int(a[i + 1]); del a[i:i + 2]
    flags = {x for x in a if x.startswith('--')}; names = [x for x in a if not x.startswith('--')]
    if not names or flags - {'--real-gpu', '--sims', '--programs'}: sys.exit(__doc__)
    if names == ['all']: names = sorted(d.name for d in LESSONS.iterdir() if d.is_dir())
    with ThreadPoolExecutor(jobs) as pool:
        list(pool.map(lambda n: record(n, '--programs' not in flags, '--sims' not in flags, '--real-gpu' in flags), names))
