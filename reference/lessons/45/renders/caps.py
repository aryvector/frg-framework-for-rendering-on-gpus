"""Lesson 45: the SPIR-V capabilities of the shaders that run once a sample, and of a plain one, as the Vulkan SDK's
glslangValidator compiles them (spirv-dis lists them).
    python caps.py > caps.out      (needs VULKAN_SDK, as the SDK's installer sets it)
Run on Windows 11 with the Vulkan SDK 1.4.357."""
import os, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
BIN = os.path.join(os.environ['VULKAN_SDK'], 'Bin')
for name, reads in [('sampleid.frag', 'gl_SampleID'), ('position.frag', 'gl_SamplePosition'),
                    ('sampleq.frag', 'a `sample in` input'), ('white.frag', 'none of them')]:
    with tempfile.TemporaryDirectory() as t:
        spv = os.path.join(t, 'x.spv')
        subprocess.run([os.path.join(BIN, 'glslangValidator'), '-V', os.path.join(HERE, 'glsl', name), '-o', spv],
                       check=True, capture_output=True)
        dis = subprocess.run([os.path.join(BIN, 'spirv-dis'), spv], check=True, capture_output=True, text=True).stdout
    caps = [line.split()[1] for line in dis.splitlines() if line.strip().startswith('OpCapability')]
    print(f'{name:14} reads {reads}: OpCapability {", ".join(caps)}')
    sys.stdout.flush()
