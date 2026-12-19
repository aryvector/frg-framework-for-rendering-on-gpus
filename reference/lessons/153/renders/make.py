"""Lesson 153, Steps 3 and 4: what the course's GPU offers, and the six reference shaders compiled for Vulkan 1.3 with
glslangValidator and checked with spirv-val.
    python make.py > make.out 2>&1
Run on Windows 11 with the Vulkan SDK 1.4.357 (its vulkaninfo, glslangValidator 16.4.0, spirv-val and spirv-dis) and
Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the
answers and frgtools), not in your copy, so it does not ship (renders/.noship)."""
import os, re, shutil, subprocess, sys, tempfile
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
BIN = os.environ['VULKAN_SDK'].replace('\\', '/') + '/Bin/'
W = tempfile.mkdtemp(prefix='make153-').replace('\\', '/')
sys.stdout.reconfigure(line_buffering=True)


def tool(name, *args):
    """Runs one of the SDK's tools; returns (exit code, its output and errors)."""
    r = subprocess.run([shutil.which(name, path=BIN) or shutil.which(name), *args], capture_output=True, text=True, encoding='utf-8', errors='replace')
    return r.returncode, r.stdout + r.stderr


for app in 'ab':
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', f'{W}/{app}'],
                   check=True, capture_output=True)

print("== the course's GPU: its name, its Vulkan version, cooperative matrices, subgroups")
info = tool('vulkaninfo')[1]
for key in ('deviceName', 'apiVersion'):
    print(re.search(r'^\s*(' + key + r'\s.*)$', info, re.M).group(1).strip())
print('VK_KHR_cooperative_matrix listed: ' + str(sum('VK_KHR_cooperative_matrix' in l for l in info.splitlines())))
wanted = r'^\s*((subgroupSize|minSubgroupSize|maxSubgroupSize|computeFullSubgroups|shaderFloat16|storageBuffer16BitAccess|vulkanMemoryModel) .*)$'
for l in sorted({re.sub(r'\s+', ' ', m.group(1)).strip() for m in re.finditer(wanted, info, re.M)}):
    print(l)

print('== the six shaders, glslangValidator --target-env vulkan1.3, then spirv-val')
SHADERS = ['a/Source/Shaders/grade_coop.comp', 'a/Source/Shaders/grade.comp', 'a/Source/Shaders/show.comp',
           'b/Source/Shaders/upscale_coop.comp', 'b/Source/Shaders/upscale.comp', 'b/Source/Shaders/show.comp']
listing = {}
for f in SHADERS:
    spv = f'{W}/{f.replace("/", "_")}.spv'
    code, log = tool('glslangValidator', '-V', '--target-env', 'vulkan1.3', f'{W}/{f}', '-o', spv)
    if code == 0: code, log = tool('spirv-val', '--target-env', 'vulkan1.3', spv)
    if code:
        print(f'{f}: FAILED'); print(log.replace(W + '/', '')); continue
    listing[f] = tool('spirv-dis', spv)[1]
    version = re.search(r'^; Version: (.*)$', listing[f], re.M).group(1)
    capabilities = ' '.join(re.findall(r'^ *OpCapability (\S+)', listing[f], re.M))
    print(f'{f}: compiled, valid; SPIR-V {version}; capabilities {capabilities}')

print("== the cooperative-matrix instructions in the real paths' shaders")
for f in (SHADERS[0], SHADERS[3]):
    found = re.findall(r'OpCooperativeMatrix(?:Load|Store|MulAdd)KHR', listing.get(f, ''))
    print(f'{f}: ' + '; '.join(f'{found.count(i)} {i}' for i in sorted(set(found))))
shutil.rmtree(W, ignore_errors=True)
