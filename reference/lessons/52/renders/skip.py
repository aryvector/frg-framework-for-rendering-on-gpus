"""A real TestEngine summary with a skip in it (Lesson 52, Step 1): Lesson 48's tests, built against the reference engine
with TestEngine.bat's flags, run on this GPU seen through the pretend layer without imageCubeArray, the way the judge
runs its smaller GPU (the validation layer above the pretend one). Prints the summary line, as TestEngine shows it.
    python skip.py <the course folder> > skip.out      (in a shell where cl runs: a VS Developer prompt)
It reads the maintainer's reference engine (reference/engine_reference), not in your copy, so it does not ship
(renders/.noship); skip.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = os.path.abspath(sys.argv[1])   # the course folder
H = f'{REF_DIR}/engine_reference'
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
W = tempfile.mkdtemp(prefix='skip52-')


def cl(args, cwd):
    r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc'] + args, cwd=cwd, capture_output=True, text=True, errors='replace')
    if r.returncode:
        sys.exit('cl failed:\n' + '\n'.join(l for l in (r.stdout + r.stderr).splitlines() if 'error' in l)[:3000])


# The course's frg, the reference engine's headers laid over its own, refimpl.cpp beside them (TestMain reads
# tools\course\Progress.hpp).
shutil.copytree(os.path.join(C, 'frg'), os.path.join(W, 'frg'), ignore=shutil.ignore_patterns('build'))
shutil.copytree(os.path.join(C, 'tools', 'course'), os.path.join(W, 'tools', 'course'))
shutil.copytree(H + '/include', os.path.join(W, 'frg', 'include'), dirs_exist_ok=True)
shutil.copy(H + '/refimpl.cpp', os.path.join(W, 'frg', 'refimpl.cpp'))
F = os.path.join(W, 'frg')
cl(['/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1',
    '/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include', 'tests\\TestMain.cpp', 'tests\\TestCraft.cpp',
    'tests\\Test48ImageViews.cpp', 'refimpl.cpp', '/Fe:' + os.path.join(W, 't.exe'), '/link', '/LIBPATH:' + SDK + '\\Lib',
    'vulkan-1.lib', 'shaderc_shared.lib'], F)
# The pretend layer and its manifest, as JudgeTests.bat builds them.
L = os.path.join(W, 'layer')
os.mkdir(L)
cl(['/O1', '/LD', '/I', os.path.join(C, 'frg', 'include'), '/I', SDK + '\\Include',
    os.path.join(C, 'tools', 'pretend-layer', 'PretendLayer.cpp'), '/Fe:' + os.path.join(L, 'VkLayer_frg_pretend.dll')], L)
shutil.copy(os.path.join(C, 'tools', 'pretend-layer', 'VkLayer_frg_pretend.json'), L)
if os.name != 'nt':   # the manifest names the library beside it with Windows' slash
    m = os.path.join(L, 'VkLayer_frg_pretend.json'); text = open(m).read().replace('.\\\\', './'); open(m, 'w').write(text)

print("Lesson 48's tests, on this GPU with imageCubeArray taken away")
print('(FRG_PRETEND=no-feature=imageCubeArray, below the validation layer):')
env = dict(os.environ, FRG_NO_RECORD='1', VK_ADD_LAYER_PATH=L, FRG_PRETEND='no-feature=imageCubeArray',
           VK_INSTANCE_LAYERS='VK_LAYER_KHRONOS_validation;VK_LAYER_FRG_pretend')   # the loader splits at ';'
r = subprocess.run([os.path.join(W, 't.exe'), '-r=plain', '-ts=L48'], cwd=F, env=env, capture_output=True, text=True,
                   errors='replace')
for line in (r.stdout + r.stderr).splitlines():
    if any(w in line for w in ('passing', 'skipped', 'FAILED')) and 'Loader Message' not in line:
        print(line)
shutil.rmtree(W, ignore_errors=True)
