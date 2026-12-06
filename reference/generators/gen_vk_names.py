"""Generate frg/include/Core/VkNames.hpp from the Vulkan registry (vk.xml): each enum's names by NUMERIC
value, so the header compiles against any Vulkan header version — newer SDKs just print more names."""
import re, sys, xml.etree.ElementTree as ET
reg = ET.parse(sys.argv[1]).getroot(); out = sys.argv[2]
WANT = ['VkResult', 'VkFormat', 'VkPresentModeKHR', 'VkColorSpaceKHR', 'VkPhysicalDeviceType', 'VkImageLayout']
values = {e: {} for e in WANT}
def add(enum, name, value):
    if enum in values and value not in values[enum]: values[enum][value] = name
for enums in reg.findall('enums'):
    if enums.get('name') in WANT:
        for e in enums.findall('enum'):
            if e.get('alias') is None and e.get('value') is not None: add(enums.get('name'), e.get('name'), int(e.get('value'), 0))
def extended(block, extnumber):
    for e in block.iter('enum'):
        ext = e.get('extends')
        if ext not in WANT or e.get('alias') is not None: continue
        if e.get('offset') is not None:
            n = int(e.get('extnumber', extnumber or 0)); v = 1000000000 + (n - 1) * 1000 + int(e.get('offset'))
            add(ext, e.get('name'), -v if e.get('dir') == '-' else v)
        elif e.get('value') is not None: add(ext, e.get('name'), int(e.get('value'), 0))
for f in reg.findall('feature'): extended(f, None)
for x in reg.find('extensions').findall('extension'):
    if x.get('supported', '') == 'disabled': continue
    extended(x, x.get('number'))
lines = ['// Generated from the Vulkan registry (vk.xml) by the maintainer bundle\'s gen_vk_names.py. Do not edit.',
         '// Names by numeric value, so this compiles against any Vulkan header: an older header just lacks the',
         '// newer enumerants, and a value this table does not know returns an empty name.', '#pragma once', '',
         '#include <string_view>', '#include <vulkan/vulkan_core.h>', '', 'namespace FRG::Core', '{', '']
for enum in WANT:
    lines.append(f'/// @brief   The name of a {enum}, or an empty view for a value this table does not know.')
    lines.append(f'[[nodiscard]] constexpr std::string_view NameOf({enum} value) noexcept')
    lines.append('{')
    lines.append('    switch (static_cast<long long>(value)) {')
    for v, n in sorted(values[enum].items()): lines.append(f'    case {v}LL: return "{n}";')
    lines.append('    default: return {};')
    lines.append('    }')
    lines.append('}\n')
# The structures vk.xml marks allowduplicate="true": the only ones that may appear more than once in a pNext chain.
stype_values = {}
for enums in reg.findall('enums'):
    if enums.get('name') == 'VkStructureType':
        for e in enums.findall('enum'):
            if e.get('value') is not None: stype_values[e.get('name')] = int(e.get('value'), 0)
for x in [*reg.findall('feature'), *reg.find('extensions').findall('extension')]:
    for e in x.iter('enum'):
        if e.get('extends') == 'VkStructureType' and e.get('offset') is not None and e.get('alias') is None:
            n = int(e.get('extnumber', x.get('number') or 0)); v = 1000000000 + (n - 1) * 1000 + int(e.get('offset'))
            stype_values[e.get('name')] = -v if e.get('dir') == '-' else v
repeatable = []
for t in reg.iter('type'):
    if t.get('category') == 'struct' and t.get('allowduplicate') == 'true' and t.get('api', 'vulkan') in ('vulkan', 'vulkan,vulkansc'):
        st = next((m.get('values') for m in t.findall('member') if m.findtext('name') == 'sType'), None)
        if st in stype_values: repeatable.append((stype_values[st], t.get('name')))
lines.append('/// @brief   Whether Vulkan allows a structure of this sType more than once in one pNext chain: true only for')
lines.append('///          the structures the registry marks allowduplicate. Every other type may appear at most once.')
lines.append('[[nodiscard]] constexpr bool MayRepeatInChain(VkStructureType type) noexcept')
lines.append('{')
lines.append('    switch (static_cast<long long>(type)) {')
for v, n in sorted(repeatable): lines.append(f'    case {v}LL:   // {n}')
lines.append('        return true;')
lines.append('    default:')
lines.append('        return false;')
lines.append('    }')
lines.append('}\n')
lines.append('} // namespace FRG::Core')
open(out, 'w').write('\n'.join(lines) + '\n')
print('  ' + ', '.join(f'{e} {len(values[e])}' for e in WANT))
