"""Lesson 96, Step 10: where GLSL asks for `flat` on a whole number passed from the vertex shader to the fragment
shader. Two small shaders, each compiled without it, by glslangValidator (the Vulkan SDK's compiler, which shaderc is
built on).
    python flat.py > flat.out 2>&1
Run on Windows 11 with the Vulkan SDK 1.4.357's glslangValidator."""
import os, subprocess, sys, tempfile

VERT = ('#version 460\nlayout(location = 0) in vec3 position;\nlayout(location = 2) in uint place;\n'
        'layout(location = 1) out uint outPlace;\nvoid main() { outPlace = place; gl_Position = vec4(position, 1.0); }\n')
FRAG = ('#version 460\nlayout(location = 1) in uint place;\nlayout(location = 0) out uint outPlace;\n'
        'void main() { outPlace = place + 1u; }\n')

sys.stdout.reconfigure(line_buffering=True)
version = subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout
print(version.splitlines()[0])
with tempfile.TemporaryDirectory() as folder:
    for name, text in (('noflat.vert', VERT), ('noflat.frag', FRAG)):
        with open(os.path.join(folder, name), 'w', newline='\n') as f:
            f.write(text)
        print(f'==== {name}: the whole number without flat')
        r = subprocess.run(['glslangValidator', '-V', name, '-o', name + '.spv'], cwd=folder,
                           capture_output=True, text=True)
        for line in (r.stdout + r.stderr).splitlines():
            if line.strip():
                print(line)
        print(f'exit code {r.returncode}')
