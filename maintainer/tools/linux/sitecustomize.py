"""Lets the maintainer tools and the lessons' measurement programs, written for Windows, run unchanged on Linux.
maintainer/env.sh puts this folder on PYTHONPATH there, so every Python process loads it when it starts. A program still
says `cl /O2 ... vulkan-1.lib` or `cmd /c shadertool.bat`; what runs is g++ or shadertool.sh. Two parts:

  subprocess   Popen translates the command (translate): cl to g++, `cmd /c X.bat` to X.sh, the SDK's tools
               (VULKAN_SDK\\Bin\\X.exe) to the system's, taskkill, tasklist, mklink and the powershell questions the
               programs ask. An option of cl's that has no translation here is an error, never dropped in silence.
  winreg       the one value the programs read: the processor's name.

VULKAN_SDK is a folder env.sh makes: Include, Lib and Bin are links to the system's.
`python3 sitecustomize.py` runs its self-check."""
import os, re, shlex, subprocess, sys, types

CXX = os.environ.get('CXX') or 'g++'
# cl's options with no counterpart or no need here
DROP = re.compile(r'/(nologo|EHsc|bigobj|utf-8|FS|Zc:.*|wd\d+|external:W\d|fp:precise|permissive-|M[DT]d?|MP\d*|F[dm].*|'
                  r'D_CRT_\w+|DNOMINMAX|DWIN32_LEAN_AND_MEAN|DEBUG.*|INCREMENTAL.*|OPT:.*|SUBSYSTEM:.*|IGNORE:.*|'
                  r'NOEXP|NOIMPLIB|IMPLIB:.*)$')
SAME = {'/c': ['-c'], '/O1': ['-Os'], '/O2': ['-O2'], '/Od': ['-O0'], '/Zi': ['-g'], '/Z7': ['-g'], '/WX': ['-Werror'],
        '/W0': ['-w'], '/w': ['-w'], '/W1': [], '/W2': [], '/W3': ['-Wall', '-Wno-unused-function'],
        '/W4': ['-Wall', '-Wextra'], '/Wall': ['-Wall', '-Wextra', '-Wpedantic'], '/Zs': ['-fsyntax-only'],
        '/fsanitize=address': ['-fsanitize=address', '-D_GLIBCXX_NO_ASSERTIONS'], '/w14296': ['-Wtype-limits'], '/LD': ['-shared', '-fPIC'], '/DLL': ['-shared', '-fPIC'], '/TP': ['-x', 'c++'], '/link': [], '/P': ['-E'],
        '/E': ['-E'], '/EP': ['-E', '-P'], '/FORCE:MULTIPLE': ['-Wl,-z,muldefs'], '/FORCE': ['-Wl,-z,muldefs']}
LIBS = {'vulkan-1.lib': ['-lvulkan'], 'shaderc_shared.lib': ['-lshaderc_shared'], 'shaderc_combined.lib': ['-lshaderc_shared'],
        'user32.lib': [], 'gdi32.lib': [], 'shell32.lib': [], 'advapi32.lib': [], 'psapi.lib': [], 'dbghelp.lib': []}


def slashes(p):
    return p.replace('\\', '/')


def cl(args):
    """g++'s arguments for cl's."""
    out, libs, srcs, exe, obj, compile_only = [], [], [], None, None, '/c' in args
    it = iter(args)
    for a in it:
        a = str(a)
        if a.startswith('-') and len(a) > 1: a = '/' + a[1:]   # cl takes both
        base = os.path.basename(slashes(a)).lower()
        if base in LIBS: libs += LIBS[base]; continue
        if a.startswith('/') and not os.path.exists(slashes(a)):
            if a in SAME: out += SAME[a]; continue
            if DROP.match(a): continue
            m = re.match(r'/(external:I|I|std:|D|U|FI|Fe:?|Fo:?|LIBPATH:|OUT:)(.*)$', a, re.S)
            if m:
                k, v = m.group(1).rstrip(':'), m.group(2)
                if not v and k != 'std': v = str(next(it))
                if k == 'external:I': k = 'external'
                if k == 'I' or k == 'external':
                    if os.path.realpath(slashes(v)) != '/usr/include':
                        out += ['-isystem' if k == 'external' else '-I', slashes(v)]
                elif k == 'std': out.append('-std=' + v)
                elif k == 'D': out.append('-D' + v)
                elif k == 'U': out.append('-U' + v)
                elif k == 'FI': out += ['-include', slashes(v)]
                elif k in ('Fe', 'OUT'): exe = slashes(v)
                elif k == 'Fo': obj = slashes(v)
                elif k == 'LIBPATH' and os.path.realpath(slashes(v)) not in ('/usr/lib', '/usr/lib64'): libs.append('-L' + slashes(v))
                continue
            if not a.endswith(('.cpp', '.c', '.obj', '.lib', '.hpp')):
                raise SystemExit(f'maintainer/tools/linux/sitecustomize.py: no translation for cl option {a}')
        srcs.append(slashes(a))
    first = os.path.splitext(os.path.basename(srcs[0]))[0] if srcs else 'a'
    if compile_only:
        if obj and obj.endswith('/') or obj and os.path.isdir(obj):
            # one object per source, in that folder, with cl's names
            return [['-c'] + [x for x in out if x != '-c'] + [s, '-o', os.path.join(obj, os.path.splitext(os.path.basename(s))[0] + '.obj')]
                    for s in srcs]
        return [out + [s, '-o', obj or os.path.splitext(os.path.basename(s))[0] + '.obj'] for s in srcs]
    if '-fsyntax-only' in out or '-E' in out: return [out + srcs]
    if exe and (exe.endswith('/') or os.path.isdir(exe)): exe = os.path.join(exe, first + '.exe')
    if exe is None: exe = first + ('.dll' if '-shared' in out else '.exe')
    elif '.' not in os.path.basename(exe): exe += '.exe'
    return [out + srcs + ['-o', exe] + libs]


def sh(script, *args):
    return ['sh', '-c', script, 'sh', *args]


def unwindows(a, cwd=None):
    """A path written with backslashes, with slashes; any other argument unchanged."""
    if '\\' not in a or '\n' in a: return a
    s = slashes(a)
    if os.path.isabs(s): return s if os.path.isdir(os.path.dirname(s)) else a
    return s if not re.search(r'[\s"*]', a) and os.path.exists(os.path.join(cwd or '.', s)) else a


def translate(argv, cwd=None):
    """The Linux command for one of the programs' Windows commands; any other command as it is."""
    argv = [os.fspath(a) for a in argv]
    name = os.path.basename(slashes(argv[0])).lower().removesuffix('.exe')
    rest = argv[1:]
    if name == 'cl':
        if not rest: return sh(f'{CXX} --version | head -1 >&2')
        # every message on standard output, as cl writes them
        runs = [shlex.join([CXX, *c]) for c in cl(rest)]
        return sh('exec 2>&1; ' + ' && '.join(runs))
    if name == 'lib':
        out = next(a[5:] for a in rest if a.startswith('/OUT:'))
        return ['ar', 'rcs', slashes(out), *(slashes(a) for a in rest if not a.startswith(('/OUT:', '/nologo')))]
    if name == 'cmd' and rest[:1] in (['/c'], ['/C']):
        if len(rest) == 2 and not os.path.exists(slashes(rest[1])):   # one string: the words of a command line
            words = [w.strip('"') for w in shlex.split(rest[1], posix=False)]
            if words == ['ver']: return ['uname', '-sr']
            rest = ['/c', *words]
        if rest[1:3] == ['mklink', '/J']: return ['ln', '-s', slashes(rest[4]), slashes(rest[3])]
        if rest[1].lower() == 'type': return ['cat', *map(slashes, rest[2:])]
        bat = slashes(rest[1])
        if bat.lower().endswith('.bat'):
            # the course's own scripts look for an SDK's Linux layout in VULKAN_SDK: they use the system's packages here
            return ['env', '-u', 'VULKAN_SDK', 'bash', bat[:-4] + '.sh', *(unwindows(a, cwd) for a in rest[2:])]
        return translate(rest[1:], cwd)
    if name == 'taskkill':
        return sh('end() { for c in $(pgrep -P "$1"); do end "$c"; done; kill -KILL "$1"; }; end "$1"', rest[rest.index('/PID') + 1])   # /T: the whole tree
    if name == 'tasklist':
        pid = next((a.split()[-1] for a in rest if a.startswith('PID eq')), None)
        return sh('ps -o comm=,pid= ' + (f'-p {pid}' if pid else '-e') + r''' | sed -E 's/^(.*[^ ]) +([0-9]+)$/"\1","\2"/' ''')
    if name == 'powershell':
        ask = rest[-1]
        if 'Win32_OperatingSystem' in ask: return sh('. /etc/os-release; echo "$PRETTY_NAME"')
        if 'Win32_Processor' in ask: return ['echo', cpu_name()]
        raise SystemExit(f'maintainer/tools/linux/sitecustomize.py: no translation for powershell {ask}')
    bare = slashes(argv[0])[:-4]   # a test program built by the course's own .sh has no .exe
    if argv[0].lower().endswith('.exe') and not os.path.exists(slashes(argv[0])) and os.path.isfile(bare): argv[0] = bare
    known = {'glslangvalidator': 'glslangValidator', 'glslang': 'glslang', 'spirv-dis': 'spirv-dis', 'spirv-as': 'spirv-as',
             'spirv-val': 'spirv-val', 'spirv-opt': 'spirv-opt', 'spirv-cross': 'spirv-cross', 'glslc': 'glslc',
             'vulkaninfo': 'vulkaninfo', 'vulkaninfosdk': 'vulkaninfo', 'python': 'python3'}
    if name in known and (argv[0].lower().endswith('.exe') or '\\' in argv[0] or '/' in argv[0] and not os.path.exists(argv[0])): argv[0] = known[name]
    elif '\\' in argv[0]: argv[0] = slashes(argv[0])
    elif name == 'vulkaninfosdk': argv[0] = 'vulkaninfo'
    if name == 'glslangvalidator':   # newer versions write errors to standard error; the programs read standard output
        return sh('exec 2>&1; exec "$@"', argv[0], *(unwindows(a, cwd) for a in rest))
    return [argv[0]] + [unwindows(a, cwd) for a in rest]


def cpu_name():
    for l in open('/proc/cpuinfo'):
        if l.startswith('model name'): return l.split(':', 1)[1].strip()
    return 'unknown'


class Popen(subprocess.Popen):
    def __init__(self, args, *a, **kw):
        if isinstance(args, str) and (m := re.match(r'cmd (?:/q )?/c ', args)):   # the whole command line as one string
            args = ['cmd', '/c', *(w.strip('"') for w in shlex.split(args[m.end():], posix=False))]
        if not kw.get('shell') and not isinstance(args, (str, bytes, os.PathLike)):
            args = translate(args, kw.get('cwd'))
        for k in ('creationflags', 'startupinfo'): kw.pop(k, None)   # console windows: none here
        try: os.getcwd()
        except FileNotFoundError: kw['cwd'] = kw.get('cwd') or '/'   # a removed folder: only Linux lets a program stand in one
        if kw.get('env'):   # the loader splits its lists at ; on Windows and at : here
            kw['env'] = {k: v.replace(';', ':') if k.startswith('VK_') else v for k, v in kw['env'].items()}
        super().__init__(args, *a, **kw)


class StartupInfo:   # what a console window looks like
    dwFlags = wShowWindow = 0


subprocess.Popen = Popen
if sys.platform != 'win32':
    subprocess.STARTUPINFO, subprocess.STARTF_USESHOWWINDOW, subprocess.CREATE_NEW_CONSOLE = StartupInfo, 1, 16
    subprocess.CREATE_NO_WINDOW = 0x08000000
winreg = types.ModuleType('winreg')
winreg.HKEY_LOCAL_MACHINE = None


class _Key:
    def __enter__(self): return self
    def __exit__(self, *e): pass


def _query(key, name):
    assert name == 'ProcessorNameString', name
    return cpu_name(), 1


winreg.OpenKey, winreg.QueryValueEx, winreg.CloseKey = lambda *a: _Key(), _query, lambda k: None
sys.modules['winreg'] = winreg


if __name__ == '__main__':
    S = '/opt/sdk'
    assert cl(['/nologo', '/std:c++20', '/EHsc', '/W3', '/O2', '/I', S + '\\Include', '/t/a.cpp', '/Fe:/t/a.exe', '/Fo:/t\\',
               '/link', '/LIBPATH:' + S + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']) == [
        ['-std=c++20', '-Wall', '-Wno-unused-function', '-O2', '-I', S + '/Include', '/t/a.cpp', '-o', '/t/a.exe',
         '-L' + S + '/Lib', '-lvulkan', '-lshaderc_shared']]
    assert cl(['/c', 'src\\a.cpp', 'b.cpp', '/Fo:out\\']) == [['-c', 'src/a.cpp', '-o', 'out/a.obj'], ['-c', 'b.cpp', '-o', 'out/b.obj']]
    assert cl(['m.cpp', '/DX="a b"', '/Fe:m']) == [['-DX="a b"', 'm.cpp', '-o', 'm.exe']]
    assert cl(['/LD', 'l.cpp', '/external:I', 'i', '/external:W0']) == [['-shared', '-fPIC', '-isystem', 'i', 'l.cpp', '-o', 'l.dll']]
    try: cl(['/arch:AVX2', 'a.cpp']); raise AssertionError('an unknown option passed')
    except SystemExit: pass
    assert translate(['cmd', '/c', 'C\\RunApps.bat', '62'])[3:] == ['bash', 'C/RunApps.sh', '62']
    assert translate([S + '\\Bin\\spirv-dis.exe', 'a\\nb'])[0] == 'spirv-dis'
    assert translate(['grep', 'a\\.b']) == ['grep', 'a\\.b']
    assert subprocess.run(['sh', '-c', 'echo $VK_X'], env={'VK_X': 'a;b'}, capture_output=True, text=True).stdout == 'a:b\n'
    print('ok')
