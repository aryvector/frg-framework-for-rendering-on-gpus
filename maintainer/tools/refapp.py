#!/usr/bin/env python3
"""refapp.py: the Windows port of refapp.sh. Builds a reference app (APPDIR holds Source/ and expected.spec, laid out as
the course's Apps/NNx) against the reference framework (the bundle's refimpl.cpp, compiled once per course folder and
cached until a header it reads, cl's flags or VULKAN_SDK changes: framework_stamp), runs it the way RunApps.bat does,
and checks the capture with the course's shadertool.bat against expected.spec. Prints each stage; exit code 0 when all
pass.

    python3 maintainer/tools/refapp.py COURSE APPDIR [--build-only] [extra app options...]
    python3 maintainer/tools/refapp.py --selftest
    from refapp import refapp; code, text = refapp(appdir, [options], course)      (as sh2py's app scripts call it)
    refapp(appdir, ['--build-only'], course, glfw=True)      (a build for --window, as converted window.sh scripts do)

With GLFW (glfw=True, or '--window' among the options or in expected.spec's args line) the app gets a real window:
GLFW 3.4 is built with cl from the course's shadertool/third_party/glfw (once, cached, the CRT RunApps.bat's cl uses),
the framework is compiled with FRG_HAS_GLFW=1 (its own cached object, refimpl-glfw.obj) and the app links glfw3.lib
user32.lib gdi32.lib shell32.lib.
Nothing else changes: the run, the capture (from the swapchain image, as with --headless_surface) and the checks.

The flags are RunApps.bat's (the selftest reads them from the course's RunApps.bat and compares). The framework is laid
out as VerifyReferenceApps.bat lays it: the course's frg with the reference headers over include/ and refimpl.cpp in
frg/src/Reference. shadertool.bat runs from the app's Build folder, never the course folder. Differences from
refapp.sh: the "[0/5] building the reference framework (once)" line goes to standard error (so an output does not depend
on whether the cache was warm); cl's messages, not g++'s, are shown when a build fails.
"""
import hashlib, os, re, shutil, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from wintools import Lock, bat_env
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

H = Path(f'{REF_DIR}/engine_reference')
CACHE = Path(f'{SCRATCH_DIR}/refapp-cache-win')
FRAMEWORK_FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/c']
APP_FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/Zi', '/W3', '/D_CRT_SECURE_NO_WARNINGS']


def sdk():
    return os.environ['VULKAN_SDK']


GLFW_SOURCES = ['context.c', 'init.c', 'input.c', 'monitor.c', 'platform.c', 'vulkan.c', 'window.c', 'egl_context.c',
                'osmesa_context.c', 'null_init.c', 'null_monitor.c', 'null_window.c', 'null_joystick.c', 'win32_module.c',
                'win32_time.c', 'win32_thread.c', 'win32_init.c', 'win32_joystick.c', 'win32_monitor.c', 'win32_window.c',
                'wgl_context.c']   # GLFW 3.4's src/CMakeLists.txt for WIN32 with GLFW_BUILD_WIN32
GLFW_FLAGS = ['/nologo', '/c', '/O2', '/W3', '/D_GLFW_WIN32', '/DUNICODE', '/D_UNICODE', '/D_CRT_SECURE_NO_WARNINGS']
GLFW_LIBS = ['user32.lib', 'gdi32.lib', 'shell32.lib']   # what GLFW's Win32 code calls


def glfw_dir(course):
    return Path(course).resolve() / 'shadertool' / 'third_party' / 'glfw'


def glfw_lib(course, say):
    """glfw3.lib built from the course's bundled GLFW: (path, '') or (None, cl's messages). As framework() does, one
    folder per stamp (cl's flags, each source's time and size), CACHE/glfw-<GLFW folder's hash>/<stamp's hash>/, built
    under another name and renamed when whole, and never changed afterwards."""
    if os.name != 'nt':   # Linux: the system's GLFW, as RunApps.sh prefers it
        r = subprocess.run(['pkg-config', '--variable=libdir', 'glfw3'], capture_output=True, text=True)
        lib = Path(r.stdout.strip() or '/usr/lib') / 'libglfw.so'
        return (lib, '') if lib.exists() else (None, '  no libglfw.so: install your system\'s GLFW package\n')
    g = glfw_dir(course)
    key = CACHE / ('glfw-' + hashlib.sha1(str(g).lower().encode()).hexdigest()[:10])
    key.mkdir(parents=True, exist_ok=True)
    srcs = [g / 'src' / s for s in GLFW_SOURCES] + list((g / 'src').glob('*.h')) + list((g / 'include').rglob('*.h'))
    stamp = '\n'.join(['cl ' + ' '.join(GLFW_FLAGS)]
                      + [f'{s} {s.stat().st_mtime_ns} {s.stat().st_size}' for s in srcs]) + '\n'
    c = key / hashlib.sha1(stamp.encode()).hexdigest()[:12]
    if (c / 'glfw3.lib').exists(): return c / 'glfw3.lib', ''
    with Lock(key / 'lock'):
        if (c / 'glfw3.lib').exists(): return c / 'glfw3.lib', ''
        # shortcut: the folders of earlier stamps stay (about 1.5 MB each); clear CACHE by hand when it grows.
        say('[0/5] building GLFW (once)')
        t = key / f'new-{os.getpid()}'
        if t.exists(): shutil.rmtree(t)   # left by a stopped run that had this process number
        t.mkdir()
        r = subprocess.run(['cl'] + GLFW_FLAGS + [str(s) for s in srcs[:len(GLFW_SOURCES)]] + ['/Fo:' + str(t) + '\\'],
                           cwd=t, capture_output=True, text=True, errors='replace')
        if r.returncode == 0:
            r = subprocess.run(['lib', '/nologo', '/OUT:' + str(t / 'glfw3.lib')]
                               + [str(o) for o in sorted(t.glob('*.obj'))],
                               cwd=t, capture_output=True, text=True, errors='replace')
        if r.returncode:
            shutil.rmtree(t, ignore_errors=True)
            return None, '  GLFW did not build\n' + ''.join(l + '\n' for l in (r.stdout + r.stderr).splitlines()[:20])
        (t / 'stamp.txt').write_text(stamp, encoding='utf-8')
        os.rename(t, c)
    return c / 'glfw3.lib', ''


def framework_stamp(course, glfw=False):
    """What the framework's object depends on, as text: cl's flags, VULKAN_SDK, and each source with its time and
    size (refimpl.cpp, the course's and the reference's headers, frg/third_party's, GLFW's for a window build)."""
    course = Path(course).resolve()
    extra = ['/DFRG_HAS_GLFW=1', '/I', str(glfw_dir(course) / 'include')] if glfw else []
    srcs = [H / 'refimpl.cpp'] + list((course / 'frg' / 'include').rglob('*.hpp')) + list((H / 'include').rglob('*.hpp')) \
        + list((course / 'frg' / 'src' / 'Core').glob('*.hpp')) \
        + [p for p in (course / 'frg' / 'third_party').rglob('*') if p.suffix in ('.h', '.hpp', '.inl')] \
        + (list((glfw_dir(course) / 'include').rglob('*.h')) if glfw else [])
    return '\n'.join(['cl ' + ' '.join(FRAMEWORK_FLAGS + ['/DFRG_HAS_SHADERC=1'] + extra), 'VULKAN_SDK ' + sdk()]
                     + [f'{s} {s.stat().st_mtime_ns} {s.stat().st_size}' for s in sorted(srcs)]) + '\n'


def framework(course, say, glfw=False):
    """The reference framework's folder for this course folder: CACHE/<course's hash>/<stamp's hash>/, holding frg/
    (the course's frg with the reference over it), stamp.txt and the object (refimpl.obj; with glfw refimpl-glfw.obj,
    compiled with FRG_HAS_GLFW=1 and GLFW's headers). A change to anything framework_stamp lists gives a new folder. A
    folder is built under another name and renamed when whole, and never changed afterwards, so an app build reading it
    in another process never sees half of one."""
    course = Path(course).resolve()
    key = CACHE / hashlib.sha1(str(course).lower().encode()).hexdigest()[:10]
    key.mkdir(parents=True, exist_ok=True)
    name = 'refimpl-glfw.obj' if glfw else 'refimpl.obj'
    extra = ['/DFRG_HAS_GLFW=1', '/I', str(glfw_dir(course) / 'include')] if glfw else []
    stamp = framework_stamp(course, glfw)
    c = key / hashlib.sha1(stamp.encode()).hexdigest()[:12]
    if (c / name).exists(): return c, 0, ''
    with Lock(key / 'lock'):
        if (c / name).exists(): return c, 0, ''
        # shortcut: the folders of earlier stamps stay (about 30 MB each); clear CACHE by hand when it grows.
        say('[0/5] building the reference framework (once)')
        t = key / f'new-{os.getpid()}'
        if t.exists(): shutil.rmtree(t)   # left by a stopped run that had this process number
        shutil.copytree(course / 'frg', t / 'frg', ignore=shutil.ignore_patterns('build', '*.cpp'))
        shutil.copytree(H / 'include', t / 'frg' / 'include', dirs_exist_ok=True)
        (t / 'frg' / 'src' / 'Reference').mkdir(parents=True, exist_ok=True)
        shutil.copy(H / 'refimpl.cpp', t / 'frg' / 'src' / 'Reference' / 'refimpl.cpp')
        r = subprocess.run(['cl'] + FRAMEWORK_FLAGS + ['/DFRG_HAS_SHADERC=1'] + extra + ['/I', 'include', '/I', 'third_party',
                            '/I', sdk() + '\\Include', 'src\\Reference\\refimpl.cpp', '/Fo:' + str(t / name)],
                           cwd=t / 'frg', capture_output=True, text=True, errors='replace')
        if r.returncode:
            shutil.rmtree(t, ignore_errors=True)
            return c, 1, '  the reference did not build\n' + ''.join(l + '\n' for l in r.stdout.splitlines()[:20])
        (t / 'stamp.txt').write_text(stamp, encoding='utf-8')
        os.rename(t, c)
    return c, 0, ''


def spec_value(spec, word):
    """The first `word ...` line's rest in expected.spec, or ''."""
    if not spec.exists(): return ''
    for l in spec.read_text(encoding='utf-8', errors='replace').splitlines():
        m = re.match(rf'^{word}\s+(.*)$', l)
        if m: return m.group(1).strip()
    return ''


def shadertool(course, args, cwd, timeout=600):
    r = subprocess.run(['cmd', '/c', str(Path(course) / 'shadertool.bat')] + args, cwd=cwd, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', env=bat_env({'FRG_NO_RECORD': '1'}), timeout=timeout)
    return r.returncode, r.stdout + r.stderr


def app_command(course, app, c, glfw=None):
    """cl's command for the app; glfw: the path of glfw3.lib for a window build, else None."""
    folder = str(app).replace('\\', '/')
    return (['cl'] + APP_FLAGS + ['/DFRG_HAS_SHADERC=1', '/I', str(c / 'frg' / 'include'),
            '/I', str(Path(course) / 'frg' / 'third_party'), '/I', sdk() + '\\Include', f'/DFRG_APP_FOLDER="{folder}"']
            + [str(p) for p in sorted((app / 'Source').glob('*.cpp'))] + [str(c / ('refimpl-glfw.obj' if glfw else 'refimpl.obj')),
            '/Fe:' + str(app / 'Build' / 'app.exe'), '/Fo:' + str(app / 'Build') + '\\', '/Fd:' + str(app / 'Build') + '\\',
            '/link', '/LIBPATH:' + sdk() + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
            + ([str(glfw)] + GLFW_LIBS if glfw else []))


def refapp(app, args, course, timeout=300, glfw=None):
    """Returns (exit code, the lines refapp.sh would have printed). glfw: build with GLFW (a real window); None means
    when '--window' is among args or in expected.spec's args line (the app gets both)."""
    out = []
    say = out.append
    app = Path(app).resolve()
    spec = app / 'expected.spec'
    if glfw is None: glfw = '--window' in list(args) + spec_value(spec, 'args').split()
    err = lambda s: print(s, file=sys.stderr, flush=True)
    lib = None
    if glfw:
        lib, msg = glfw_lib(course, err)
        if lib is None: return 1, msg
    c, code, msg = framework(course, err, glfw)
    if code: return 1, msg
    build = app / 'Build'
    build.mkdir(parents=True, exist_ok=True)
    say('[2/5] building the app')
    r = subprocess.run(app_command(course, app, c, lib), cwd=build, capture_output=True, text=True, errors='replace')
    (build / 'app.log').write_text(r.stdout + r.stderr, encoding='utf-8')
    if r.returncode:
        out += (r.stdout + r.stderr).splitlines()[:30]
        return 1, ''.join(l + '\n' for l in out)
    if args[:1] == ['--build-only']: return 0, ''.join(l + '\n' for l in out)
    shader = spec_value(spec, 'shader').split()[0] if spec_value(spec, 'shader') else ''
    if shader:
        say(f'[3/5] checking the shader {shader}')
        rc, text = shadertool(course, [str(app / 'Source' / shader), '--check', str(spec), '--methods-only'], build)
        (build / 'shader.log').write_text(text, encoding='utf-8')
        if rc:
            out += text.splitlines(); return 1, ''.join(l + '\n' for l in out)
    say('[4/5] running the app')
    outdir = app / 'Output' / 'RunApps'
    shutil.rmtree(outdir, ignore_errors=True); outdir.mkdir(parents=True)
    env = {**os.environ, 'PATH': sdk() + '\\Bin;' + os.environ['PATH']}
    p = subprocess.Popen([str(build / 'app.exe'), '--output_folder', str(outdir), '--output_image', str(outdir / 'capture.png')]
                         + spec_value(spec, 'args').split() + list(args), cwd=build, stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace', env=env)
    try:
        log, _ = p.communicate(timeout=timeout); rc = p.returncode
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)
        log, _ = p.communicate(); rc = 124
    (build / 'run.log').write_text(log, encoding='utf-8')
    out += [l for l in log.splitlines() if re.search(r'ERROR|WARNING|Validation|SYNC-HAZARD', l)][:10]
    if rc:
        say(f'  exit code {rc if rc < 2 ** 31 else rc - 2 ** 32}')
        out += log.splitlines()[-5:]
        return 1, ''.join(l + '\n' for l in out)
    if not (outdir / 'capture.png').exists(): say('  no capture'); return 1, ''.join(l + '\n' for l in out)
    if not spec.exists(): say('  (no expected.spec yet: not checked)'); return 0, ''.join(l + '\n' for l in out)
    say('[5/5] checking what it drew')
    rc, text = shadertool(course, ['--check-image', str(outdir / 'capture.png'), '--spec', str(spec)], build)
    out += text.splitlines()
    return rc, ''.join(l + '\n' for l in out)


def selftest():
    """The flags must be RunApps.bat's: read from the course's RunApps.bat and compared."""
    bat = Path(f'{COURSE_DIR}/RunApps.bat').read_text(encoding='utf-8', errors='replace')
    fw = re.search(r'^cl (/nologo .*?) !SHADERC_DEF!', bat, re.M).group(1).split()
    ap = re.search(r'^cl (/nologo .*?) !SHADERC_DEF!', bat[bat.index('[2/5]'):], re.M).group(1).split()
    assert fw == FRAMEWORK_FLAGS, (fw, FRAMEWORK_FLAGS)
    assert ap == APP_FLAGS, (ap, APP_FLAGS)
    assert 'vulkan-1.lib !SHADERC_LIB!' in bat and '"/DFRG_APP_FOLDER=\\"!APP_FOLDER!\\""' in bat
    import tempfile
    with tempfile.TemporaryDirectory() as t:
        s = Path(t, 'expected.spec')
        s.write_text('# x\nshader Shaders/a.frag\nargs  --width 64 --height 32\nargs --other\n', encoding='utf-8')
        assert spec_value(s, 'shader') == 'Shaders/a.frag' and spec_value(s, 'args') == '--width 64 --height 32'
        assert spec_value(Path(t, 'none.spec'), 'args') == ''
    # GLFW: the Windows sources are exactly those GLFW's own CMakeLists.txt compiles for WIN32 (a GLFW update that
    # adds a file fails here, not at link time), and only a window build links GLFW and the FRG_HAS_GLFW object.
    cm = (glfw_dir(COURSE_DIR) / 'src' / 'CMakeLists.txt').read_text(encoding='utf-8')
    blocks = [re.search(r'add_library\(glfw([^)]*)\)', cm).group(1),
              re.search(r'elseif \(WIN32\)\s*target_sources\(([^)]*)\)', cm).group(1),
              cm[cm.index('if (GLFW_BUILD_WIN32)'):].split('endif()')[0]]
    wanted = sorted(set(re.findall(r'\b(\w+\.c)\b', ' '.join(blocks))))
    assert sorted(GLFW_SOURCES) == wanted, (sorted(GLFW_SOURCES), wanted)
    c = Path('C:/x/cache')
    plain, win = app_command('C:/x/course', Path('C:/x/app'), c), app_command('C:/x/course', Path('C:/x/app'), c, Path('C:/g/glfw3.lib'))
    assert str(c / 'refimpl.obj') in plain and not any('glfw' in x.lower() for x in plain), plain
    assert str(c / 'refimpl-glfw.obj') in win and str(c / 'refimpl.obj') not in win, win
    assert win[-4:] == [str(Path('C:/g/glfw3.lib'))] + GLFW_LIBS and win.index('/link') < win.index(GLFW_LIBS[0]), win
    assert win[:win.index('/link')] == [x.replace('refimpl.obj', 'refimpl-glfw.obj') for x in plain[:plain.index('/link')]]
    cache_selftest()
    print('selftest ok')


def cache_selftest():
    """The framework cache and the --window choice, on a stand-in reference (one line of C++, built with cl in a temp
    folder): a frg/third_party header, cl's flags and VULKAN_SDK each change the stamp; a rebuild goes to a new folder,
    which appears only when whole, and leaves the earlier one as it was (glfw_lib's too, on stand-in GLFW sources);
    '--window' in expected.spec's args line, or
    among the options, gives a GLFW build."""
    global H, CACHE, FRAMEWORK_FLAGS, glfw_lib, framework
    import tempfile
    saved = H, CACHE, FRAMEWORK_FLAGS, glfw_lib, framework, os.environ['VULKAN_SDK'], subprocess.run
    with tempfile.TemporaryDirectory(prefix='refapp-') as td:
        t = Path(td)
        try:
            H, CACHE = t / 'ref', t / 'cache'
            course = t / 'course'
            for f, text in ((H / 'refimpl.cpp', 'int frg_selftest = 1;\n'),
                            (H / 'include' / 'Ref.hpp', '#pragma once\n'),
                            (course / 'frg' / 'include' / 'A.hpp', '#pragma once\n'),
                            (course / 'frg' / 'src' / 'Core' / 'C.hpp', '#pragma once\n'),
                            (course / 'frg' / 'src' / 'Core' / 'x.cpp', 'int x;\n'),
                            (course / 'frg' / 'third_party' / 'glm' / 'b.inl', '// b\n'),
                            (course / 'frg' / 'third_party' / 'c.h', '// c\n')):
                f.parent.mkdir(parents=True, exist_ok=True)
                f.write_text(text, encoding='utf-8')
            inl, h = course / 'frg' / 'third_party' / 'glm' / 'b.inl', course / 'frg' / 'third_party' / 'c.h'
            # the stamp: each thing the object depends on changes it
            s0 = framework_stamp(course)
            later = lambda p: os.utime(p, ns=(p.stat().st_atime_ns, p.stat().st_mtime_ns + 10 ** 9))
            later(inl)
            assert framework_stamp(course) != s0, 'a frg/third_party .inl is not in the stamp'
            s0 = framework_stamp(course)
            os.environ['VULKAN_SDK'] = saved[5] + '-other'
            assert framework_stamp(course) != s0, 'VULKAN_SDK is not in the stamp'
            os.environ['VULKAN_SDK'] = saved[5]
            FRAMEWORK_FLAGS = saved[2] + ['/O2']
            assert framework_stamp(course) != s0, "cl's flags are not in the stamp"
            FRAMEWORK_FLAGS = saved[2]
            assert framework_stamp(course) == s0
            # the build: while cl runs, every folder other builds may read is whole (it holds its object)
            seen = []
            def run(argv, **kw):
                if argv[0] == 'cl':
                    key = next(CACHE.iterdir())
                    seen.append([(d.name, (d / 'refimpl.obj').exists()) for d in key.iterdir() if d.is_dir()
                                 and not d.name.startswith('new-')])
                return saved[6](argv, **kw)
            subprocess.run = run
            said = []
            c1, code, msg = framework(course, said.append)
            assert code == 0 and said == ['[0/5] building the reference framework (once)'], (code, msg, said)
            assert seen == [[]], seen
            assert (c1 / 'refimpl.obj').exists() and (c1 / 'frg' / 'include' / 'Ref.hpp').exists() \
                and (c1 / 'frg' / 'include' / 'A.hpp').exists() and not (c1 / 'frg' / 'src' / 'Core' / 'x.cpp').exists()
            assert (c1 / 'stamp.txt').read_text(encoding='utf-8') == framework_stamp(course)
            assert framework(course, said.append) == (c1, 0, '') and len(said) == 1, said   # no second build
            before = sorted((str(p), p.stat().st_mtime_ns, p.stat().st_ino) for p in c1.rglob('*'))
            later(h)   # a frg/third_party header changed: a new folder, built beside the first, which stays as it was
            c2, code, msg = framework(course, said.append)
            assert code == 0 and c2 != c1 and len(said) == 2 and seen[1] == [(c1.name, True)], (c2, said, seen)
            assert sorted((str(p), p.stat().st_mtime_ns, p.stat().st_ino) for p in c1.rglob('*')) == before
            assert (c2 / 'refimpl.obj').exists() and not [d for d in c1.parent.iterdir() if d.name.startswith('new-')]
            # GLFW's library, on stand-in sources: the same, while cl and lib run
            g = glfw_dir(course)
            for f, text in [(g / 'src' / s, f'int glfw_selftest_{s[:-2]} = 1;\n') for s in GLFW_SOURCES] \
                    + [(g / 'src' / 'internal.h', '// i\n'), (g / 'include' / 'GLFW' / 'glfw3.h', '// g\n')]:
                f.parent.mkdir(parents=True, exist_ok=True)
                f.write_text(text, encoding='utf-8')
            gseen = []
            def run(argv, **kw):
                if argv[0] in ('cl', 'lib'):
                    key = next(d for d in CACHE.iterdir() if d.name.startswith('glfw-'))
                    gseen.append([(d.name, (d / 'glfw3.lib').exists()) for d in key.iterdir() if d.is_dir()
                                  and not d.name.startswith('new-')])
                return saved[6](argv, **kw)
            subprocess.run = run
            said = []
            l1, msg = glfw_lib(course, said.append)
            assert l1 and l1.exists() and said == ['[0/5] building GLFW (once)'], (msg, said)
            assert gseen == [[], []], gseen   # while cl and lib ran, no folder but new-* existed
            assert glfw_lib(course, said.append) == (l1, '') and len(said) == 1, said   # no second build
            before = sorted((str(p), p.stat().st_mtime_ns, p.stat().st_ino) for p in l1.parent.rglob('*'))
            later(g / 'include' / 'GLFW' / 'glfw3.h')
            l2, msg = glfw_lib(course, said.append)
            assert l2 and l2 != l1 and l2.exists() and len(said) == 2, (l2, msg, said)
            assert gseen[2:] == [[(l1.parent.name, True)]] * 2, gseen
            assert sorted((str(p), p.stat().st_mtime_ns, p.stat().st_ino) for p in l1.parent.rglob('*')) == before
            assert not [d for d in l1.parent.parent.iterdir() if d.name.startswith('new-')]
            subprocess.run = saved[6]
            # --window: from the options or from expected.spec's args line, unless glfw is given
            glfw_lib = lambda course_, say: (None, 'GLFW\n')
            framework = lambda course_, say, glfw=False: (t, 1, 'plain\n')
            app = t / 'app'
            app.mkdir()
            assert refapp(app, [], course) == (1, 'plain\n')
            assert refapp(app, ['--window'], course) == (1, 'GLFW\n')
            (app / 'expected.spec').write_text('args --window --frames 1\n', encoding='utf-8')
            assert refapp(app, [], course) == (1, 'GLFW\n'), "expected.spec's --window is not seen"
            assert refapp(app, [], course, glfw=False) == (1, 'plain\n')
        finally:
            H, CACHE, FRAMEWORK_FLAGS, glfw_lib, framework, os.environ['VULKAN_SDK'], subprocess.run = saved


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['--selftest']: selftest(); sys.exit(0)
    if len(a) < 2: raise SystemExit(__doc__)
    code, text = refapp(a[1], a[2:], a[0])
    sys.stdout.write(text)
    sys.exit(code)
