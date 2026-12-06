"""What `discard` compiles to, by glslang version and Vulkan target: Lesson 103b's count.frag and Lesson 105b's
hedge.frag, each compiled with every glslangValidator named on the command line (the Vulkan SDK's when none is), for
Vulkan 1.2 (SPIR-V 1.5) and Vulkan 1.3 (SPIR-V 1.6, what the engine's shaderc and shadertool target), then the opcodes
that end a fragment and the capability demote needs, from the SDK's spirv-dis.
    python3 discard.py [glslangValidator ...] > discard.out
Run on Windows 11 with the Vulkan SDK 1.4.357, whose glslangValidator is 16.4.0, the only glslang on this machine.
It reads the maintainer's reference apps (reference_apps/103b and 105b), so it does not ship (renders/.noship);
discard.out ships."""
import os, re, subprocess, sys, tempfile
from collections import Counter
from pathlib import Path
HERE = Path(__file__).resolve().parent; SDK = Path(os.environ['VULKAN_SDK'])
SHADERS = [HERE.parent.parent.parent / 'reference_apps' / '103b' / 'Source' / 'Shaders' / 'count.frag',
           HERE.parent.parent.parent / 'reference_apps' / '105b' / 'Source' / 'Shaders' / 'hedge.frag']
OPS = re.compile(r'OpCapability DemoteToHelperInvocation|OpKill|OpTerminateInvocation|OpDemoteToHelperInvocation')
B = Path(tempfile.mkdtemp(prefix='discard10-'))
for g in sys.argv[1:] or [str(SDK / 'Bin' / 'glslangValidator.exe')]:
    print('==== ' + subprocess.run([g, '--version'], capture_output=True, text=True).stdout.splitlines()[0])
    for s in SHADERS:
        for env in ('vulkan1.2', 'vulkan1.3'):
            r = subprocess.run([g, '-V', '--target-env', env, str(s), '-o', str(B / 'out.spv')], capture_output=True, text=True)
            if r.returncode:
                print(f'{s.name}, --target-env {env}: did not compile'); print(r.stdout + r.stderr); continue
            dis = subprocess.run([str(SDK / 'Bin' / 'spirv-dis.exe'), str(B / 'out.spv')], capture_output=True, text=True).stdout
            ops = Counter(OPS.findall(dis))
            print(f'{s.name}, --target-env {env}: ' + '; '.join(f'{n} {op}' for op, n in sorted(ops.items())))
for f in B.iterdir(): f.unlink()
B.rmdir()
