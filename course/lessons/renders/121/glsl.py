"""Lesson 121, Step 11: what glslangValidator says of ignoreIntersectionEXT written as a call, with brackets.
    python glsl.py > glsl.out
Run on Windows 11 with the Vulkan SDK 1.4.357's glslangValidator (16.4.0). It writes the shader into a new temporary
folder, compiles it there, prints what the compiler printed (blank lines dropped) and its exit code."""
import os, subprocess, sys, tempfile

SHADER = """#version 460
#extension GL_EXT_ray_tracing : require
hitAttributeEXT vec2 bary;
void main() { if (fract(bary.x * 4.0) < 0.5) ignoreIntersectionEXT(); }
"""

with tempfile.TemporaryDirectory() as folder:
    with open(os.path.join(folder, 'paren.rahit'), 'w', encoding='utf-8', newline='\n') as f:
        f.write(SHADER)
    command = ['glslangValidator', '-V', '--target-env', 'vulkan1.2', 'paren.rahit']
    print(' '.join(command))
    r = subprocess.run(command + ['-o', 'paren.spv'], cwd=folder, capture_output=True, text=True)
    for line in (r.stdout + r.stderr).splitlines():
        if line.strip():
            print(line)
    print(f'exit code {r.returncode}')
sys.exit(0)
