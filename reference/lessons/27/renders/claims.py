"""Lesson 27's smaller claims: what the course's GPU offers (vulkaninfo), what shadertool's source enables, and what
glslang makes of the answer's %. Run on Windows 11 with the Vulkan SDK 1.4.357 (vulkaninfo, glslangValidator, spirv-dis)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`. Runs nothing in the course folder.
Not in your copy: it compiles the answer, ../shaders/step-12.frag.
    python3 claims.py COURSE > claims.out"""
import re, subprocess, sys, tempfile
from pathlib import Path

H = Path(__file__).resolve().parent
C = Path(sys.argv[1])
T = Path(tempfile.mkdtemp(prefix='c27-'))

print("== the course's GPU (vulkaninfo)")
vi = subprocess.run(['vulkaninfo'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()
want = re.compile(r'deviceName|subTexelPrecisionBits|robustImageAccess|samplerMirrorClampToEdge|VK_KHR_maintenance8 ')
for l in sorted({' ' + re.sub(r'\s{2,}', ' ', l.strip()) for l in vi if want.search(l)}):
    print(l)

print("== what shadertool's src/main.cpp names (a feature it never names, it never enables)")
main = (C / 'shadertool' / 'src' / 'main.cpp').read_text(encoding='utf-8', errors='replace').splitlines()
for w in ('robustImageAccess', 'robustImageAccess2', 'maintenance8', 'samplerMirrorClampToEdge'):
    word = re.compile(r'\b' + w + r'\b')
    print(f'  {w}: {sum(1 for l in main if word.search(l))} lines')

print("== lines of shadertool/src that name any robustness at all (the feature, robustImageAccess2, or a pipeline's "
      "VkPipelineRobustnessCreateInfo)")
src = [l for f in sorted((C / 'shadertool' / 'src').iterdir()) if f.is_file()
       for l in f.read_text(encoding='utf-8', errors='replace').splitlines()]
print(f'  robust, any case, in src/*: {sum(1 for l in src if "robust" in l.lower())} lines')
print(f'  PipelineRobustness, in src/*: {sum(1 for l in src if "PipelineRobustness" in l)} lines')

print("== glslang on the answer (shaders/step-12.frag): instructions counted in its SPIR-V")
subprocess.run(['glslangValidator', '-V', '-S', 'frag', str(H.parent / 'shaders' / 'step-12.frag'), '-o', str(T / 'a.spv')],
               capture_output=True, check=True)
dis = subprocess.run(['spirv-dis', str(T / 'a.spv')], capture_output=True, text=True, check=True).stdout.splitlines()
for op in ('OpUMod', 'OpSMod', 'OpSRem', 'OpImageFetch', 'OpBranchConditional', 'OpSelect'):
    print(f'  {op}: {sum(1 for l in dis if f"= {op} " in l or f" {op} " in l)}')
ver = subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0]
print('  ' + ver)
for f in T.iterdir(): f.unlink()
T.rmdir()
