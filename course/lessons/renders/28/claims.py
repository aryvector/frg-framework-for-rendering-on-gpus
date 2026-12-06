r"""Lesson 28: the course GPU's facts the page quotes that no render shows (vulkaninfo), the floor's texture, and what each
GLSL read compiles to. It reads no answer and no shader of the lesson (it compiles five one-line shaders of its own).
    python claims.py > claims.out      (in lessons\renders\28 of your course folder)
Needs the Vulkan SDK's vulkaninfo, glslangValidator and spirv-dis on PATH, and Pillow. Run on Windows 11 with the Vulkan
SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`."""
import re, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image

COURSE = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[3]

print("== vulkaninfo: the course's GPU, its sub-texel precision and anisotropy")
vi = subprocess.run(['vulkaninfo'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout.splitlines()
want = re.compile(r'^\s+(deviceName|driverInfo|subTexelPrecisionBits|maxSamplerAnisotropy|samplerAnisotropy|'
                  r'samplerFilterMinmax)\s+=')
for l in sorted({'  ' + l.strip() for l in vi if want.match(l)}):
    print(l)

print("== shader-specs/checks.png, the floor's texture: its size, its colours, and the first row's runs")
im = Image.open(COURSE / 'shader-specs' / 'checks.png').convert('RGB'); w, h = im.size
print(f"  {w} x {h} texels; colours: " + ", ".join(f"rgb{c}: {n}" for n, c in sorted(im.getcolors())))
row = [im.getpixel((x, 0)) for x in range(w)]; runs = [1]
for a, b in zip(row, row[1:]): runs[-1:] = [runs[-1] + 1] if a == b else [runs[-1], 1]
print("  row 0, run lengths: " + " ".join(map(str, runs)))
odd = sum(1 for y in range(h) for x in range(w)
          if im.getpixel((x, y)) != ((230,) * 3 if (x // 4 + y // 4) % 2 == 0 else (30,) * 3))
print(f"  texels that are not 230 where x/4 + y/4 is even and 30 where it is odd: {odd}")

print("== what each GLSL read compiles to (glslangValidator, spirv-dis): the instructions the checks look for")
W = Path(tempfile.mkdtemp(prefix='c28-'))
for f in ("texture(u_tex, v_uv)", "textureLod(u_tex, v_uv, 0.0)", "texelFetch(u_tex, ivec2(1, 2), 0)",
          "vec4(textureSize(u_tex, 0), 0.0, 1.0)", "vec4(texture(u_shadow, vec3(v_uv, 0.5)))"):
    (W / 'r.frag').write_text('#version 450\nlayout(location = 0) in vec2 v_uv;\nlayout(location = 0) out vec4 out_color;\n'
                              'layout(set = 0, binding = 0) uniform sampler2D u_tex;\n'
                              'layout(set = 0, binding = 1) uniform sampler2DShadow u_shadow;\n'
                              f'void main() {{ out_color = {f}; }}\n')
    subprocess.run(['glslangValidator', '-V', '-S', 'frag', '-o', str(W / 'r.spv'), str(W / 'r.frag')],
                   capture_output=True, check=True)
    dis = subprocess.run(['spirv-dis', str(W / 'r.spv')], capture_output=True, text=True, check=True).stdout
    print(f"  {f}: " + ''.join(op + ' ' for op in sorted(set(re.findall(r'OpImage[A-Za-z]*', dis)))))
for p in W.iterdir(): p.unlink()
W.rmdir()
ver = subprocess.run(['glslangValidator', '--version'], capture_output=True, text=True).stdout.splitlines()[0]
print(f'  ({ver})')
