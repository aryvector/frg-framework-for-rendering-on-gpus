"""Lesson 49, Steps 10 and 12: three mistakes the page names, made in the lesson's answer (answer/src/Formats/Formats.cpp),
with what each one gives printed, not only which test fails.
    python worked.py <your course folder> > worked.out      (in a shell where cl runs: a VS Developer prompt)
Reads the lesson's answer and the reference engine's headers (not in your copy), so it does not ship (renders/.noship).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), TestEngine.bat's flags (cl, /W3, no optimization).
1. DecodeTexel looping over all four entries of FormatInfo::components instead of FormatInfo::componentCount.
2. FloatToSmallFloat with its mantissa cut at 2^m - 1, so a mantissa that rounds up to 2^m cannot carry.
3. Unsupported without its refusal of R16G16_S10_5_NV, which the table (from the 1.3.275 registry) calls SINT:
   1.0 in its fixed point, 5 bits of fraction, is stored as 32 (the bytes 20 00)."""
import os, shutil, subprocess, sys, tempfile
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = os.path.abspath(sys.argv[1])
A = f'{REF_DIR}/lessons/49/answer/src/Formats/Formats.cpp'
H = f'{REF_DIR}/engine_reference'
W = tempfile.mkdtemp(prefix='worked49-')
shutil.copytree(os.path.join(C, 'frg', 'include'), os.path.join(W, 'include'))
shutil.copytree(os.path.join(H, 'include'), os.path.join(W, 'include'), dirs_exist_ok=True)   # the reference's Result templates
MAIN = r'''#include <Formats/Formats.hpp>
#include <cmath>
#include <cstdio>
using namespace FRG::Formats;
int main()
{
    const std::byte r8[1] = {std::byte{51}};
    auto t = DecodeTexel(VK_FORMAT_R8_UNORM, r8);
    std::printf("  DecodeTexel(R8_UNORM, byte 51): rgba = %g %g %g %g%s\n", t->rgba[0], t->rgba[1], t->rgba[2], t->rgba[3],
                std::isnan(t->rgba[0]) ? " (the first is a NaN)" : "");
    std::printf("  FloatToSmallFloat(65520, 5, 10, true) = 0x%04X\n", FloatToSmallFloat(65520.0f, 5u, 10u, true));
    const std::byte s10[4] = {std::byte{0x20}, std::byte{0}, std::byte{0x20}, std::byte{0}};
    auto s = DecodeTexel(VK_FORMAT_R16G16_S10_5_NV, s10);
    if (s) std::printf("  DecodeTexel(R16G16_S10_5_NV, bytes 20 00 20 00): rgba = %g %g %g %g\n", s->rgba[0], s->rgba[1], s->rgba[2], s->rgba[3]);
    else std::printf("  DecodeTexel(R16G16_S10_5_NV, bytes 20 00 20 00): %s\n", s.GetError().Detail().c_str());
}
'''
open(os.path.join(W, 'main.cpp'), 'w', encoding='utf-8').write(MAIN)
t = open(A, encoding='utf-8').read()
t = '\n'.join(l for l in t.splitlines() if not l.startswith('//@@')) + '\n'
loop = 'for (uint32_t i = 0; i < f->componentCount; ++i)\n    {\n        const FormatComponent& c = f->components[i];\n        const uint64_t v = raw[i];'
carry = 'static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale));'
fixed = '    if (f->format == VK_FORMAT_R16G16_S10_5_NV)'
for s in (loop, carry, fixed): assert t.count(s) == 1, s
VERSIONS = [
    ('as_given', 'the answer as given', t),
    ('four_slots', "DecodeTexel's loop over all four components, not componentCount", t.replace(loop, loop.replace('i < f->componentCount', 'i < 4u'))),
    ('no_carry', "FloatToSmallFloat's mantissa cut at 2^m - 1 (no carry)",
     t.replace(carry, 'std::min(static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale)), static_cast<uint64_t>(scale) - 1u);')),
    ('no_fixed_refusal', "R16G16_S10_5_NV not refused: read as the table's SINT", t.replace(fixed, '    if (false)')),
]
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/I', os.path.join(W, 'include'), '/I', os.path.join(C, 'frg', 'src', 'Formats'),
         '/I', os.path.join(os.environ['VULKAN_SDK'], 'Include')]
for name, title, text in VERSIONS:
    open(os.path.join(W, name + '.cpp'), 'w', encoding='utf-8').write(text)
    r = subprocess.run(['cl', *FLAGS, 'main.cpp', name + '.cpp', '/Fe:' + name + '.exe'], cwd=W, capture_output=True, text=True,
                       errors='replace')
    if r.returncode:
        print('\n'.join([l for l in r.stdout.splitlines() if 'error' in l][:5])); sys.exit(1)
    for o in ('main.obj', name + '.obj'):
        if os.path.exists(os.path.join(W, o)): os.remove(os.path.join(W, o))
for name, title, _ in VERSIONS:
    print(f'== {title}', flush=True)
    r = subprocess.run([os.path.join(W, name + '.exe')], capture_output=True, text=True)
    sys.stdout.write(r.stdout.replace('\r\n', '\n')); sys.stdout.flush()
shutil.rmtree(W, ignore_errors=True)
