"""Lesson 43, Step 11: the answer with an input the quad's vertex shader does not write, v_normal at location 1,
declared and never read, run through the lesson's checks.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 vnormal.py COURSE > vnormal.out"""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # the course's shadertool.bat as a learner runs it; no progress is written
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
W = Path(tempfile.mkdtemp(prefix='vn43-'))
OUT = 'layout(location = 0) out vec4 out_color;'
src = (H.parent / 'shaders' / 'step-11.frag').read_text()
assert src.count(OUT) == 1
(W / 'vnormal.frag').write_text(src.replace(OUT, 'layout(location = 1) in vec3 v_normal;\n' + OUT))
def st(*args, extra=None):
    """shadertool.bat with these arguments, run from W; standard error merged into standard output, in order."""
    return subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=W, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace',
                          env={**ENV, **(extra or {})})
# the validation layer the loader loads for shadertool (the library, and its manifest's version), and the GPU
r = st('--file', 'vnormal.frag', '--headless', '--size', 2, 2, '--out', 'layer.png', extra={'VK_LOADER_DEBUG': 'layer'})
lib = next((l.split('Loading layer library ')[1].strip() for l in r.stdout.splitlines()
            if 'Loading layer library' in l and 'khronos_validation' in l), None)
if lib:
    import json
    man = Path(re.sub(r'\.dll$', '.json', lib.replace('\\.\\', '\\')))
    layer = json.loads(man.read_text())['layer']
    print(f"== {layer['name']} {layer['api_version']} ({'the Vulkan SDK' if 'VulkanSDK' in man.parts else 'not the SDK'})")
else:
    print('== the loader loaded no validation layer')
info = st('--info').stdout.splitlines()
print('== ' + '; '.join(next(l.strip() for l in info if l.startswith(k)) for k in ('device ', 'api version')))
for i, line in enumerate((W / 'vnormal.frag').read_text().splitlines(), 1):
    if 'v_normal' in line: print(f'{i}:{line}')
r = st('--file', 'vnormal.frag', '--check', C / 'shader-specs' / 'lesson43.spec')
print(r.stdout.rstrip())
print(f'exit {r.returncode}')
shutil.rmtree(W, ignore_errors=True)
