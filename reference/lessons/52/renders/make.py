"""Lesson 52's measurements: measure52.cpp, plain Vulkan, run once per world of the judge, and the pretend layer below
and above the validation layer.
    python make.py <your course folder> > make.out      (in a shell where cl runs: a VS Developer prompt)
It builds the course's pretend layer (tools\\pretend-layer) and measure52.cpp with cl, as JudgeTests.bat builds them,
in a temporary folder, and reads the worlds from testing\\52-ask-before-you-test\\judge.txt.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
C = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else '.')   # the course folder
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']
sys.stdout.reconfigure(line_buffering=True)
W = tempfile.mkdtemp(prefix='make52-')


def cl(args):
    r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc'] + args, cwd=W, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.exit('cl failed:\n' + r.stdout + r.stderr)


# The pretend layer and its manifest, as JudgeTests.bat builds them.
cl(['/O1', '/LD', '/I', os.path.join(C, 'frg', 'include'), '/I', SDK + '\\Include',
    os.path.join(C, 'tools', 'pretend-layer', 'PretendLayer.cpp'), '/Fe:' + os.path.join(W, 'VkLayer_frg_pretend.dll')])
shutil.copy(os.path.join(C, 'tools', 'pretend-layer', 'VkLayer_frg_pretend.json'), W)
if os.name != 'nt':   # the manifest names the library beside it with Windows' slash
    m = os.path.join(W, 'VkLayer_frg_pretend.json'); text = open(m).read().replace('.\\\\', './'); open(m, 'w').write(text)
cl(['/O1', '/I', SDK + '\\Include', os.path.join(HERE, 'measure52.cpp'), '/Fe:' + os.path.join(W, 'm52.exe'),
    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'])

worlds = {}
with open(os.path.join(C, 'testing', '52-ask-before-you-test', 'judge.txt'), encoding='utf-8') as f:
    for line in f:
        if line.startswith('world:'):
            fields = [x.strip() for x in line[len('world:'):].split('|')]
            worlds[fields[0]] = fields[2]

VALIDATION_FIRST = 'VK_LAYER_KHRONOS_validation;VK_LAYER_FRG_pretend'   # the judge's order; the loader splits at ';'
PRETEND_FIRST = 'VK_LAYER_FRG_pretend;VK_LAYER_KHRONOS_validation'


def world(title, pretend, layers, *args):
    """measure52 in one world: FRG_PRETEND and the instance layers set as the judge sets them."""
    print(title)
    env = {k: v for k, v in os.environ.items() if k not in ('VK_ADD_LAYER_PATH', 'VK_INSTANCE_LAYERS', 'FRG_PRETEND')}
    if pretend:
        env.update(VK_ADD_LAYER_PATH=W, VK_INSTANCE_LAYERS=layers, FRG_PRETEND=pretend)
        if env.get('VK_LAYER_PATH'):   # where set, the loader reads it and not VK_ADD_LAYER_PATH: the layer goes in both
            env['VK_LAYER_PATH'] = W + ';' + env['VK_LAYER_PATH']
    r = subprocess.run([os.path.join(W, 'm52.exe'), 'validation'] + list(args), env=env, capture_output=True, text=True,
                       errors='replace')
    sys.stdout.write(''.join(l + '\n' for l in (r.stdout + r.stderr).splitlines() if 'Loader Message' not in l))
    print()


world('this GPU, as it is:', '', '')
world('the smaller GPU:', worlds['smaller'], VALIDATION_FIRST)
world('the GPU without anisotropic filtering:', worlds['no-aniso'], VALIDATION_FIRST)
# Which layer sees the pretend device: the one below it. R16G16B16A16_UNORM's sampling taken away, in both orders.
NO16 = 'no-format-feature=VK_FORMAT_R16G16B16A16_UNORM:SAMPLED_IMAGE'
world('no sampling of R16G16B16A16_UNORM, the validation layer above the pretend layer:', NO16, VALIDATION_FIRST)
world('no sampling of R16G16B16A16_UNORM, the pretend layer above the validation layer:', NO16, PRETEND_FIRST)
# The same calls on this GPU, the messenger returning VK_TRUE as the tests' does: the layer stops what it reports.
world('this GPU, the messenger returning VK_TRUE, as the tests\' messenger does:', '', '', 'stop')
shutil.rmtree(W, ignore_errors=True)
