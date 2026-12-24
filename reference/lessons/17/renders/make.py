"""Lesson 17's measurements: the compute module of Test17Modules.hpp, word by word and as spirv-dis reads it, the
generator's registered name from the SPIR-V registry (the SDK's spir-v.xml), and (iface/) what the validation layer
says when two stages, or a shader and its pipeline layout, disagree: pipelines created on this machine's GPU, layer on;
and the DescriptorSet glslang writes for a resource declared without set =; then the same pipelines again, with a
messenger that returns VK_TRUE (iface.cpp's "stop"), as the tests' does.
    python make.py <course folder> > make.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (glslangValidator, spirv-dis,
spirv-val, its loader and validation layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only
Vulkan device. iface.cpp is built with cl /nologo /std:c++20 /EHsc /W3 /bigobj /D_CRT_SECURE_NO_WARNINGS /wd5046 and the
SDK's Include and Lib folders: TestEngine.bat's flags without /Zi and its third_party folder, which iface.cpp does not
use. Writes nothing outside a temporary folder, which it removes."""
import os, re, shutil, struct, subprocess, sys, tempfile
from pathlib import Path
sys.stdout.reconfigure(newline='\n')
R = Path(__file__).resolve().parent; C = Path(sys.argv[1]); SDK = os.environ['VULKAN_SDK']
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
B = Path(tempfile.mkdtemp(prefix='make17-'))


def run(*args, check=True):
    r = subprocess.run([str(a) for a in args], capture_output=True, text=True, errors='replace')
    if check and r.returncode: sys.exit(f'{args[0]} failed:\n{r.stdout}{r.stderr}')
    return r


# the three modules of Test17Modules.hpp, as .spv files
text = (C / 'frg' / 'tests' / 'Test17Modules.hpp').read_text(encoding='utf-8')
for name, body in re.findall(r'inline const std::vector<uint32_t> (\w+) = \{(.*?)\};', text, re.S):
    words = [int(w, 16) for w in re.findall(r'0x([0-9a-f]{8})u', body)]
    (B / (name + '.spv')).write_bytes(struct.pack(f'<{len(words)}I', *words))
spv = B / 'kCompute.spv'
print('== the first 13 words of kCompute')
for i, x in enumerate(struct.unpack('<13I', spv.read_bytes()[:52])): print(f'{i:2}  0x{x:08x}')
print('== spirv-val')
if run('spirv-val', '--target-env', 'vulkan1.3', spv, check=False).returncode == 0: print('kCompute: valid')
print('== spirv-dis --raw-id')
print(run('spirv-dis', '--raw-id', '--no-color', spv).stdout, end='')
print('== the generator, tool 8, in spir-v.xml')
xml = next(p for p in (Path(SDK, 'Include', d, 'spir-v.xml') for d in ('spirv-headers', 'spirv')) if p.exists()).read_text(encoding='utf-8')   # the SDK's folder, or Arch's
entry = re.search(r'<id value="8" [^>]*>', xml).group(0)
print(re.search(r'vendor="[^"]*" *tool="[^"]*"', entry).group(0))
print('== interface mismatches, validation layer on', flush=True)
shaders = sorted((R / 'iface').glob('*.vert')) + sorted((R / 'iface').glob('*.frag'))
for s in shaders: run('glslangValidator', '-V', '--target-env', 'vulkan1.3', s, '-o', B / (s.name + '.spv'))
r = subprocess.run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(R / 'iface' / 'iface.cpp'), '/Fe:iface.exe',
                    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=B, capture_output=True, text=True,
                   errors='replace')
if r.returncode: sys.exit(f'iface.cpp did not build:\n{r.stdout}')
print(run(B / 'iface.exe', B.as_posix()).stdout, end='')
print('== glslang on a resource written without set = (iface/noset.frag)')
for n, line in enumerate((R / 'iface' / 'noset.frag').read_text().splitlines(), 1):
    if 'binding' in line: print(f'{n}:{line}')
for line in run('spirv-dis', '--raw-id', '--no-color', B / 'noset.frag.spv').stdout.splitlines():
    if re.search(r'OpDecorate %[0-9]+ (Binding|DescriptorSet)', line): print(line)
print('== the same pipelines, the messenger returning VK_TRUE, as the tests\' messenger does (each message\'s VUID only)',
      flush=True)
print(run(B / 'iface.exe', B.as_posix(), 'stop').stdout, end='')
shutil.rmtree(B, ignore_errors=True)
