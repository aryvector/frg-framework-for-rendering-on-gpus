"""Visual Studio's compiler for the course's Python checks: the environment frg/FindCompiler.bat sets up (cl, link and
dumpbin on PATH, INCLUDE and LIB), and the flags frg/TestEngine.bat compiles the engine's tests with.

    import msvc
    env = msvc.env()                                   # None, with the reason printed, when no compiler was found
    subprocess.run([msvc.tool('cl'), *msvc.TEST_FLAGS, *msvc.includes(), '/c', 'tests/Test01UniqueHandle.cpp'], env=env)
"""
import os, shutil, subprocess, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FRG = ROOT / 'frg'
_env = None

# As TestEngine.bat, less /Zi (nothing here is debugged) and /W3 (the checks read errors, not warnings).
TEST_FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
              '/external:I', str(FRG / 'third_party'), '/external:W0']


def env():
    """The environment after FindCompiler.bat, read back with `set`."""
    global _env
    if os.name != 'nt': return dict(os.environ)   # Linux: maintainer/tools/linux/sitecustomize.py turns cl's command lines into g++'s
    if _env is None:
        system = os.path.join(os.environ.get('SystemRoot', r'C:\Windows'), 'System32')   # Windows' find and where, not Git's
        r = subprocess.run(f'call "{FRG / "FindCompiler.bat"}" >nul 2>&1 && set', shell=True, capture_output=True,
                           text=True, errors='replace', env={**os.environ, 'PATH': system + os.pathsep + os.environ.get('PATH', '')})
        found = dict(l.split('=', 1) for l in r.stdout.splitlines() if '=' in l and not l.startswith('='))
        if r.returncode or found.get('FRG_COMPILER_FOUND') != '1':
            print('  no Visual Studio compiler found: run frg\\CheckSetup.bat'); return None
        _env = {**os.environ, **found}
    return _env


def tool(name):
    """cl, link or dumpbin, by full path from env()'s PATH: Windows looks a program up on the PATH of the process that
    starts it, not of the environment it is given, and Git's own link.exe can come first there."""
    return shutil.which(name, path=env()['PATH']) or name


def vulkan_include():
    sdk = os.environ.get('VULKAN_SDK', '')
    return str(Path(sdk) / 'Include') if sdk and (Path(sdk) / 'Include' / 'vulkan' / 'vulkan.h').exists() else None


def shaderc():
    """(define, library) as TestEngine.bat: shaderc is used when the SDK has its header and import library."""
    sdk = Path(os.environ.get('VULKAN_SDK', ''))
    if (sdk / 'Include' / 'shaderc' / 'shaderc.hpp').exists() and (sdk / 'Lib' / 'shaderc_shared.lib').exists():
        return ['/DFRG_HAS_SHADERC=1'], [str(sdk / 'Lib' / 'shaderc_shared.lib')]
    return [], []


def includes(tests=True):
    out = ['/I', str(FRG / 'include'), '/I', str(FRG / 'third_party')]
    if tests: out += ['/I', str(FRG / 'tests')]
    if vulkan_include(): out += ['/I', vulkan_include()]
    return out


def vulkan_lib():
    return str(Path(os.environ.get('VULKAN_SDK', '')) / 'Lib' / 'vulkan-1.lib')


def bat(command, cwd, timeout):
    """A course .bat, as a learner runs it: cmd /c, no progress recorded. (returncode, output). The command line goes to
    cmd as written: a list would have its quotes escaped as \\", which cmd does not read. Windows' own folder goes first
    on PATH, as in a learner's prompt: run from Git Bash, the scripts' `find /c` found Git's find, which searched the
    whole drive (measured: TestEngine.bat 1 waited out 900 s)."""
    system = os.path.join(os.environ.get('SystemRoot', r'C:\Windows'), 'System32')
    e = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': system + os.pathsep + os.environ.get('PATH', '')}
    with tempfile.TemporaryFile() as out:
        r = subprocess.run('cmd /c ' + command, cwd=cwd, env=e, stdout=out, stderr=subprocess.STDOUT,
                           timeout=timeout, stdin=subprocess.DEVNULL)
        out.seek(0)
        return r.returncode, out.read().decode('utf-8', 'replace')
