#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 49, Steps 10 and 12: two mistakes the page names, made in the lesson's answer (answer/src/Formats/Formats.cpp),
# with what each one gives printed, not only which test fails.
#   bash worked.sh COURSE > worked.out
# 1. DecodeTexel looping over all four entries of FormatInfo::components instead of FormatInfo::componentCount.
# 2. FloatToSmallFloat with its mantissa cut at 2^m - 1, so a mantissa that rounds up to 2^m cannot carry.
# 3. Unsupported without its refusal of R16G16_S10_5_NV, which the table (from the 1.3.275 registry) calls SINT:
#    1.0 in its fixed point, 5 bits of fraction, is stored as 32 (the bytes 20 00).
set -eu
C=$1; A=${MAINTAINERS}/lessons/49/answer/src/Formats/Formats.cpp; H=${MAINTAINERS}/engine_reference; W=$(mktemp -d -p "${TMPDIR:-/tmp}")
cp -r "$C/frg/include" "$W/include"; cp -r "$H/include/." "$W/include/"   # the reference's Result templates, as make.sh
cat > "$W/main.cpp" <<'CPP'
#include <Formats/Formats.hpp>
#include <cstdio>
using namespace FRG::Formats;
int main()
{
    const std::byte r8[1] = {std::byte{51}};
    auto t = DecodeTexel(VK_FORMAT_R8_UNORM, r8);
    std::printf("  DecodeTexel(R8_UNORM, byte 51): rgba = %g %g %g %g\n", t->rgba[0], t->rgba[1], t->rgba[2], t->rgba[3]);
    std::printf("  FloatToSmallFloat(65520, 5, 10, true) = 0x%04X\n", FloatToSmallFloat(65520.0f, 5u, 10u, true));
    const std::byte s10[4] = {std::byte{0x20}, std::byte{0}, std::byte{0x20}, std::byte{0}};
    auto s = DecodeTexel(VK_FORMAT_R16G16_S10_5_NV, s10);
    if (s) std::printf("  DecodeTexel(R16G16_S10_5_NV, bytes 20 00 20 00): rgba = %g %g %g %g\n", s->rgba[0], s->rgba[1], s->rgba[2], s->rgba[3]);
    else std::printf("  DecodeTexel(R16G16_S10_5_NV, bytes 20 00 20 00): %s\n", s.GetError().Detail().c_str());
}
CPP
python3 - "$A" "$W" <<'PY'
import sys
src, w = sys.argv[1:]
t = open(src).read()
t = '\n'.join(l for l in t.splitlines() if not l.startswith('//@@'))
loop = ('    for (uint32_t i = 0; i < f->componentCount; ++i)\n    {\n        const FormatComponent& c = f->components[i];\n'
        '        const uint64_t v = raw[i];')
carry = 'static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale));'
fixed = '    if (f->format == VK_FORMAT_R16G16_S10_5_NV)'
for s in (loop, carry, fixed): assert t.count(s) == 1, s
open(w + '/as_given.cpp', 'w').write(t)
open(w + '/four_slots.cpp', 'w').write(t.replace(loop, loop.replace('i < f->componentCount', 'i < 4u')))
open(w + '/no_carry.cpp', 'w').write(t.replace(carry, 'std::min(static_cast<uint64_t>(std::nearbyint((fraction * 2.0 - 1.0) * scale)), static_cast<uint64_t>(scale) - 1u);'))
open(w + '/no_fixed_refusal.cpp', 'w').write(t.replace(fixed, '    if (false)'))
PY
for v in as_given four_slots no_carry no_fixed_refusal; do
    g++ -std=c++20 -O0 -I "$W/include" -I "$C/frg/src/Formats" "$W/main.cpp" "$W/$v.cpp" -o "$W/$v" 2> "$W/$v.log" || { grep -m5 error "$W/$v.log"; exit 1; }
done
echo "== the answer as given"; "$W/as_given"
echo "== DecodeTexel's loop over all four components, not componentCount"; "$W/four_slots"
echo "== FloatToSmallFloat's mantissa cut at 2^m - 1 (no carry)"; "$W/no_carry"
echo "== R16G16_S10_5_NV not refused: read as the table's SINT"; "$W/no_fixed_refusal"
rm -rf "$W"
