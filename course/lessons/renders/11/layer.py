"""Lesson 11, Steps 7 and 15: what the validation layer says about a block never freed (leak.cpp), and how often a new
allocation gets a handle value already freed, with and without the layer (handles.cpp). The loader's own lines name
the layer library it loaded and that layer's manifest version.
    python layer.py > layer.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Built with cl and TestEngine.bat's
flags."""
import json, os, re, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent; SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='layer11-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
for p in ('leak', 'handles'):
    r = subprocess.run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(R / f'{p}.cpp'), f'/Fe:{p}.exe',
                        '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=W, capture_output=True, text=True,
                       errors='replace')
    if r.returncode: print(f'{p}.cpp did not build:\n{r.stdout}'); sys.exit(1)
def run(p, env=None):
    r = subprocess.run([str(W / f'{p}.exe')], capture_output=True, text=True, errors='replace', env=env)
    return (r.stdout + r.stderr).splitlines()

print('== the layer library the loader loaded:')
debug = run('leak', {**os.environ, 'VK_LOADER_DEBUG': 'layer'})
lib = next(l for l in debug if 'Loading layer library' in l and 'validation' in l)
print(re.sub(r'^.*Loading layer library ', 'Library: ', lib))
manifest = Path(re.sub(r'\.dll$', '.json', lib.split('Loading layer library ')[1].replace('\\.\\', '\\')))
if sys.platform != 'win32': manifest = Path('/usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json')   # Linux's loader gives the library's name alone
print(f'its manifest, {manifest}: "api_version": "{json.loads(manifest.read_text())["layer"]["api_version"]}"')
print('== leak.cpp (its messenger returns VK_FALSE):')
print('\n'.join(l for l in run('leak') if l.startswith(('layer', 'one', 'no '))))
print('== handles.cpp, twice:')
for i in range(2): print('\n'.join(l for l in run('handles') if l.startswith('validation')))
for f in W.iterdir(): f.unlink()
W.rmdir()
