"""msvc_env.py OUT: writes OUT (work/toolchain/msvc.sh), the environment vcvars64.bat sets (PATH additions, INCLUDE,
LIB, LIBPATH, ...) as bash exports, so Git Bash and the Python tools find cl.exe without a Developer Command Prompt.
The Visual Studio install is the newest one vswhere lists WITH the C++ tools (a Community without them is skipped).
env.sh runs it once, when OUT is missing; delete OUT to redo it after a Visual Studio update."""
import os, subprocess, sys
from pathlib import Path

VSWHERE = Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)'), 'Microsoft Visual Studio', 'Installer', 'vswhere.exe')


def vcvars():
    r = subprocess.run([str(VSWHERE), '-latest', '-products', '*', '-requires',
                        'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'],
                       capture_output=True, text=True)
    root = r.stdout.strip().splitlines()[-1] if r.returncode == 0 and r.stdout.strip() else ''
    bat = Path(root, 'VC', 'Auxiliary', 'Build', 'vcvars64.bat')
    if not root or not bat.is_file():
        sys.exit('msvc_env.py: no Visual Studio with the C++ build tools (vswhere found none): see maintainer/README.md')
    return bat


def env_of(bat):
    env = {**os.environ, 'PATH': str(VSWHERE.parent) + r';C:\Windows\System32;' + os.environ['PATH']}
    r = subprocess.run(f'cmd /c ""{bat}" >nul && set"', capture_output=True, text=True, env=env, shell=True)
    if r.returncode: sys.exit(r.stderr)
    return dict(l.split('=', 1) for l in r.stdout.splitlines() if '=' in l)


def main():
    out = Path(sys.argv[1])
    bat = vcvars()
    before = {k.upper(): v for k, v in os.environ.items()}
    after = {k.upper(): v for k, v in env_of(bat).items()}
    assert 'cl.exe' in subprocess.run('where cl', shell=True, capture_output=True, text=True, env=after).stdout
    old_path = set(p.lower() for p in before.get('PATH', '').split(';'))
    added = [p for p in after['PATH'].split(';') if p and p.lower() not in old_path]
    lines = [f'# written by maintainer/toolchain/msvc_env.py from {bat.name} ({bat.parents[3].name})']
    for k, v in sorted(after.items()):
        if k == 'PATH' or before.get(k) == v or k.startswith('=') or k in ('PROMPT',): continue
        lines.append(f"export {k}='{v}'")
    unix = ':'.join(subprocess.run(['cygpath', '-u', p], capture_output=True, text=True).stdout.strip() for p in added)
    lines.append(f'export PATH="{unix}:$PATH"')
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text('\n'.join(lines) + '\n')
    print(f'{out.name}: {len(lines) - 2} variables, {len(added)} PATH entries')


if __name__ == '__main__':
    main()
