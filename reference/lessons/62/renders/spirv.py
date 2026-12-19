"""Lesson 62: the two apps' compute shaders (the maintainer's answer files, as after their last step), compiled for
Vulkan 1.3 as the framework compiles them (shaderc for Vulkan 1.3, Lesson 21, Step 9; here glslangValidator with the
same target): the SPIR-V version, the instructions the checks look for, and the extensions and capabilities each
compiles to.
    python spirv.py > spirv.out
Run on Windows 11 with the Vulkan SDK 1.4.357 (its glslangValidator and spirv-dis). It reads the maintainer's files (the
answers, frgtools' unmark.py), not in your copy, so it does not ship (renders/.noship). Ported by hand from spirv.sh."""
import os, re, subprocess, sys, tempfile
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
B = tempfile.mkdtemp(prefix='spirv-').replace('\\', '/')
for app in ('a', 'b'):
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', f'{B}/{app}'],
                   check=True, capture_output=True)
for s in ('a/Source/Shaders/sparkle.comp', 'b/Source/Shaders/occupancy.comp'):
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', f'{B}/{s}', '-o', f'{B}/s.spv'],
                   check=True, capture_output=True)
    text = subprocess.run(['spirv-dis', f'{B}/s.spv'], check=True, capture_output=True, text=True).stdout
    print(f'{os.path.basename(s)}: SPIR-V {re.search(r"Version: ([0-9.]+)", text).group(1)}')
    for op in ('OpGroupNonUniformFMax', 'OpGroupNonUniformIAdd', 'OpGroupNonUniformAny', 'OpGroupNonUniformElect',
               'OpControlBarrier', 'OpAtomicIAdd'):
        n = sum(1 for l in text.splitlines() if f' {op} ' in l)
        if n: print(f'  {op:<24} {n}')
    print('  extensions:' + ''.join(' ' + e for e in re.findall(r'OpSourceExtension "([^"]*)"', text)))
    print('  capabilities:' + ''.join(' ' + c for c in re.findall(r'OpCapability ([A-Za-z]+)', text)))
