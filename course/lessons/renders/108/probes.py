"""Lesson 108's three small looks at this machine, each written to its own file beside this script:
    python probes.py      (in a shell where cl runs: a VS Developer prompt)
probe108.out: probe108.cpp built with cl and run: every message the validation layer sends, at every severity and of
every type, for four label cases and a name given with no type; its messenger returns VK_FALSE.
fault-extensions.out: what vulkaninfo says of the GPU's name and Vulkan version, and every line that mentions a fault.
loader-exports.out: the commands the Vulkan loader, vulkan-1.dll, exports by name (dumpbin /exports).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
vulkaninfo) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']


def write(name, text):
    with open(os.path.join(HERE, name), 'w', encoding='utf-8', newline='\n') as f: f.write(text)


# probe108.out
B = tempfile.mkdtemp(prefix='probe108-')
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/I', SDK + '\\Include', os.path.join(HERE, 'probe108.cpp'),
                    '/Fe:' + os.path.join(B, 'p108.exe'), '/Fo:' + B + '\\', '/link', '/LIBPATH:' + SDK + '\\Lib',
                    'vulkan-1.lib'], cwd=B, capture_output=True, text=True, errors='replace')
if r.returncode: raise SystemExit('probe108.cpp did not build:\n' + r.stdout + r.stderr)
p = subprocess.run([os.path.join(B, 'p108.exe')], cwd=B, capture_output=True, text=True, errors='replace')
write('probe108.out', p.stdout + p.stderr + f'exit code {p.returncode}\n')
shutil.rmtree(B, ignore_errors=True)

# fault-extensions.out
info = subprocess.run(['vulkaninfo'], capture_output=True, text=True, errors='replace').stdout.splitlines()
out = '== vulkaninfo: the lines with deviceName or apiVersion, each once\n'
out += ''.join(l + '\n' for l in sorted({l for l in info if re.search(r'deviceName|apiVersion', l)}))
out += '== vulkaninfo: how many lines name device_fault (either case)\n'
out += f'{sum(1 for l in info if "device_fault" in l.lower())}\n'
out += '== vulkaninfo: the lines with "fault" (either case), each once\n'
out += ''.join(l + '\n' for l in sorted({l for l in info if 'fault' in l.lower()}))
write('fault-extensions.out', out)

# loader-exports.out
if os.name == 'nt':
    dll = os.path.join(os.environ['SystemRoot'], 'System32', 'vulkan-1.dll')
    version = subprocess.run(['powershell', '-NoProfile', '-Command', f"(Get-Item '{dll}').VersionInfo.FileVersion"],
                             capture_output=True, text=True).stdout.strip()
    names = [m.group(1) for m in (re.match(r'\s+\d+\s+[0-9A-F]+\s+[0-9A-F]+\s+(\w+)', l) for l in
             subprocess.run(['dumpbin', '/nologo', '/exports', dll], capture_output=True, text=True).stdout.splitlines()) if m]
    out = f'== the loader: %SystemRoot%\\System32\\vulkan-1.dll, file version {version}\n== dumpbin /exports: '
else:
    so = os.path.realpath(next(p for d in ('/usr/lib', '/usr/lib64', '/usr/lib/x86_64-linux-gnu')
                               if os.path.exists(p := d + '/libvulkan.so.1')))
    names = [l.split()[-1] for l in subprocess.run(['nm', '-D', '--defined-only', so], capture_output=True, text=True).stdout.splitlines()]
    out = f'== the loader: libvulkan.so.1, which is {os.path.basename(so)}\n== nm -D: '
vk = [n for n in names if n.startswith('vk')]
out += f'commands named vk...\n{len(vk)}\n'
out += f'== of them, names with DebugUtils\n{sum(1 for n in vk if "DebugUtils" in n)}\n'
out += '== of them, names ending in KHR or EXT\n' + ''.join(n + '\n' for n in sorted(vk) if n.endswith(('KHR', 'EXT')))
write('loader-exports.out', out)
