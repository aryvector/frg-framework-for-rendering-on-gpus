"""Run b10 (texture() in place of textureLod(..., 0.0) in App B's ao.comp) passes every check. Why: in a compute shader
glslang compiles texture() to a sample at an explicit level 0, the same instruction textureLod gives. Both shaders
compiled, their sampling instructions printed, and the two modules compared.
    python texture.py > texture.out
Run on Windows 11 with the Vulkan SDK 1.4.357's glslangValidator and spirv-dis. It reads the answer's App B (not in your
copy), so it does not ship (renders/.noship). Ported by hand from texture.sh."""
import filecmp, os, re, shutil, subprocess, sys, tempfile
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
sys.stdout.reconfigure(line_buffering=True)

def call(argv, cwd=None):
    return subprocess.run(argv, cwd=cwd, capture_output=True, text=True, encoding='utf-8', errors='replace')

with tempfile.TemporaryDirectory() as t:
    call([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/b', f'{t}/ref'])
    shutil.copytree(f'{t}/ref', f'{t}/b10')
    patch = open(f'{HERE}/variants/b10-texture-implicit.patch', encoding='utf-8').read().split('\n', 2)[2]
    with open(f'{t}/b10.patch', 'w', encoding='utf-8', newline='\n') as f:
        f.write(patch)
    r = call(['git', 'apply', '-p1', '--whitespace=nowarn', f'{t}/b10.patch'], cwd=f'{t}/b10')
    assert r.returncode == 0, r.stderr
    print(call(['glslangValidator', '--version']).stdout.splitlines()[0])
    for v in ('ref', 'b10'):
        shader = f'{t}/{v}/Source/Shaders/ao.comp'
        r = call(['glslangValidator', '--target-env', 'vulkan1.3', '-V', shader, '-o', f'{t}/{v}.spv'])
        if r.returncode != 0:
            print(f'{v} did not compile'); sys.exit(1)
        read = re.search(r'texture[A-Za-z]*\(cobbles[^)]*\)', open(shader, encoding='utf-8').read()).group(0)
        print(f'== {v}: {read}')
        for l in call(['spirv-dis', '--no-header', '--no-color', f'{t}/{v}.spv']).stdout.splitlines():
            if 'OpImageSample' in l:
                print(l.strip())
    print('the two modules: ' + ('identical' if filecmp.cmp(f'{t}/ref.spv', f'{t}/b10.spv', shallow=False) else 'different'))
