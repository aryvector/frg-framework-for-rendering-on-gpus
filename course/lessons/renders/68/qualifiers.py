"""Lesson 68, Step 4: what the compiler does with `writeonly` and `readonly`. Two small compute shaders, each breaking
its qualifier once: a load from a `writeonly` image, a store to a `readonly` buffer. Each is compiled with the Vulkan
SDK's glslangValidator, and what it says is printed.
    python qualifiers.py > qualifiers.out
Run on Windows 11 with the Vulkan SDK 1.4.357 (glslangValidator 16.4.0)."""
import os, subprocess, sys, tempfile

SHADERS = {
    'load from a writeonly image': (
        '#version 450\n'
        'layout(local_size_x = 8, local_size_y = 8) in;\n'
        'layout(set = 0, binding = 0, rgba16f) uniform writeonly image2D sign;\n'
        'void main() { vec4 v = imageLoad(sign, ivec2(0)); imageStore(sign, ivec2(1), v); }\n'),
    'store to a readonly buffer': (
        '#version 450\n'
        'layout(local_size_x = 64) in;\n'
        'layout(set = 0, binding = 0, std430) readonly buffer Strokes { vec4 strokes[]; };\n'
        'void main() { strokes[0] = vec4(1.0); }\n'),
}

tool = os.path.join(os.environ['VULKAN_SDK'], 'Bin', 'glslangValidator.exe')
version = subprocess.run([tool, '--version'], capture_output=True, text=True).stdout.splitlines()[0]
print(version)
with tempfile.TemporaryDirectory() as d:
    for title, text in SHADERS.items():
        path = os.path.join(d, 'shader.comp')
        with open(path, 'w', newline='\n') as f: f.write(text)
        r = subprocess.run([tool, '-V', 'shader.comp', '-o', os.devnull], cwd=d, capture_output=True, text=True)
        print(f'== {title}')
        sys.stdout.write(text)
        for line in (r.stdout + r.stderr).splitlines():
            if line.startswith('ERROR: shader.comp'): print('  ' + line)
        print(f'  exit code {r.returncode}')
