"""Lesson 42, Step 1: the tests' bindless.comp compiled with the Vulkan SDK's glslangValidator, as it is and with its
#extension line left out.
    python glsl_ext.py > glsl_ext.out      (the Vulkan SDK's Bin folder on PATH)
Run on Windows 11 with the Vulkan SDK 1.4.357 (glslangValidator 16.4.0)."""
import os, subprocess, tempfile
from pathlib import Path

SHADER = ('#version 450\n'
          '#extension GL_EXT_nonuniform_qualifier : require\n'
          'layout(local_size_x = 1) in;\n'
          'layout(set = 0, binding = 0) uniform sampler2D textures[];\n'
          'layout(set = 1, binding = 0) buffer Out { vec4 v[]; } outBuf;\n'
          'void main() { for (int i = 0; i < 3; ++i) outBuf.v[i] = texture(textures[i], vec2(0.5)); }\n')
W = Path(tempfile.mkdtemp(prefix='glsl42-'))
print(subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0])
for name, text in (('bindless.comp', SHADER),
                   ('without.comp', SHADER.replace('#extension GL_EXT_nonuniform_qualifier : require\n', ''))):
    (W / name).write_text(text, newline='\n')
    r = subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', name, '-o', name + '.spv'],
                       cwd=W, capture_output=True, text=True)
    print(f'== {name}: exit code {r.returncode}')
    for l in r.stdout.splitlines():
        if l.strip() and l.strip() != name: print(l.rstrip())
for f in W.iterdir(): f.unlink()
W.rmdir()
