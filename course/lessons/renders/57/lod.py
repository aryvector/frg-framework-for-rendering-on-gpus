"""What a compute shader's three ways of reading the sky compile to (the Vulkan SDK's glslangValidator, then spirv-dis):
textureLod at level 0, texture with no level, and texelFetch of one texel.
    python lod.py > lod.out
Run on Windows 11 with the Vulkan SDK 1.4.357 (glslangValidator 16.4.0, spirv-dis)."""
import os, re, subprocess, tempfile

B = tempfile.mkdtemp()
for call in ['textureLod(sky, vec2(0.5), 0.0)', 'texture(sky, vec2(0.5))', 'texelFetch(sky, ivec2(64), 0)']:
    with open(os.path.join(B, 't.comp'), 'w', newline='\n') as f:
        f.write('#version 450\n'
                'layout(local_size_x = 1) in;\n'
                'layout(set = 0, binding = 0) uniform sampler2D sky;\n'
                'layout(set = 0, binding = 1, rgba8) uniform writeonly image2D picture;\n'
                f'void main() {{ imageStore(picture, ivec2(0), {call}); }}\n')
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', os.path.join(B, 't.comp'), '-o',
                    os.path.join(B, 't.spv')], stdout=subprocess.DEVNULL, check=True)
    print(call + ':')
    dis = subprocess.run(['spirv-dis', os.path.join(B, 't.spv')], capture_output=True, text=True, check=True).stdout
    for l in dis.splitlines():
        if re.search('OpImageSample|OpImageFetch', l):
            print(re.sub(r'^ *%[0-9]* = ', '  ', l))
for n in os.listdir(B): os.remove(os.path.join(B, n))
os.rmdir(B)
