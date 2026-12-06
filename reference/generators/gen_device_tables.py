"""Generate frg/include/Devices/FeatureStructs.hpp and the function list of Devices/DeviceFunctions.hpp from the Vulkan
registry (vk.xml). Only what vulkan_core.h declares: no platform extensions (Win32, Xlib ...), no provisional ones.
Usage: gen_device_tables.py vk.xml OUT_DIR"""
import re, sys, xml.etree.ElementTree as ET
reg = ET.parse(sys.argv[1]).getroot(); out = sys.argv[2]
types = {t.get('name'): t for t in reg.find('types').findall('type') if t.get('name')}
# Where each type and command comes from: a core version or an extension (name, its type, platform, provisional).
origin_type, origin_cmd = {}, {}
for f in reg.findall('feature'):
    if 'vulkan' not in f.get('api', 'vulkan').split(','): continue
    for r in f.findall('require'):
        for t in r.findall('type'): origin_type.setdefault(t.get('name'), ('core', f.get('name'), f.get('number')))
        for c in r.findall('command'): origin_cmd.setdefault(c.get('name'), ('core', f.get('name'), f.get('number')))
# An extension's own requirements first; a block with depends= is another extension's command shared, so it comes last.
for shared in (False, True):
    for x in reg.find('extensions').findall('extension'):
        sup = x.get('supported', '').split(',')
        if 'vulkan' not in sup: continue
        bad = x.get('platform') is not None or x.get('provisional') == 'true'
        for r in x.findall('require'):
            if 'vulkan' not in r.get('api', 'vulkan').split(','): continue
            if (r.get('depends') is not None) != shared: continue
            for t in r.findall('type'): origin_type.setdefault(t.get('name'), ('ext', x.get('name'), x.get('type'), bad))
            for c in r.findall('command'): origin_cmd.setdefault(c.get('name'), ('ext', x.get('name'), x.get('type'), bad))
# Names an older header (1.3.275, checked) lacks although it defines their extension's macro: added in a later revision.
import os
LATE = set(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'late_names.txt')).read().split()) \
    if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'late_names.txt')) else set()
def guard_of(macro, name): return f'{macro}) && (VK_HEADER_VERSION > 275' if name in LATE else macro
def ok_type(n):
    o = origin_type.get(n)
    return o is not None and (o[0] == 'core' or not o[3])
# ---- feature structures ----
structs = []
for n, t in types.items():
    if t.get('category') != 'struct' or t.get('alias'): continue
    ext = (t.get('structextends') or '').split(',')
    if 'VkPhysicalDeviceFeatures2' not in ext or not ok_type(n): continue
    if 'vulkan' not in t.get('api', 'vulkan').split(','): continue
    stype = None; members = []
    for m in t.findall('member'):
        if 'vulkan' not in m.get('api', 'vulkan').split(','): continue
        mt = m.find('type').text; mn = m.find('name').text
        if mn == 'sType': stype = m.get('values')
        elif mt == 'VkBool32' and m.find('enum') is None and '[' not in ''.join(m.itertext()): members.append(mn)
    o = origin_type[n]
    # The guard: the extension's macro, or VK_VERSION_1_x for core (the registry's feature names, VK_BASE_VERSION_1_2
    # and the like, are not macros vulkan_core.h defines).
    guard = o[1] if o[0] == 'ext' else 'VK_VERSION_' + o[2].replace('.', '_')
    structs.append((n, stype, o[1] if o[0] == 'ext' else '', o[2] if o[0] == 'core' else '', members, guard))
structs.sort()
core10 = [m.find('name').text for m in types['VkPhysicalDeviceFeatures'].findall('member')]
L = ['/**', ' * @file    FeatureStructs.hpp', ' * @brief   Every Vulkan feature structure, its type, its name and its VkBool32 members, from the Vulkan registry.', " * @details Generated from the Vulkan registry (vk.xml) by the maintainer bundle's gen_device_tables.py. Do not edit.", ' *          Every structure that extends VkPhysicalDeviceFeatures2 in vulkan_core.h: its type, its name, where it comes', ' *          from, and its VkBool32 members by name. DeviceFeatureSet (Lesson 06) reads it to fill and to name features.', ' *          Each entry is inside #ifdef of the macro vulkan_core.h defines for its extension or version, so an older', ' *          Vulkan header compiles it too, with fewer entries.', ' */',
     '#pragma once', '', '#include <cstddef>', '#include <span>', '#include <string_view>', '',
     '#include <vulkan/vulkan_core.h>', '', 'namespace FRG::Devices', '{', '',
     '/// One VkBool32 member of a feature structure: where it is, and its name.',
     'struct FeatureMember final', '{', '    size_t           offset;   ///< from the start of the structure', '    std::string_view name;', '};', '',
     '/// One feature structure, as the registry describes it.',
     'struct FeatureStructInfo final', '{',
     '    VkStructureType               sType;',
     '    std::string_view              name;        ///< "VkPhysicalDeviceMeshShaderFeaturesEXT"',
     '    std::string_view              extension;   ///< the extension that brings it, or empty for core Vulkan',
     '    std::string_view              version;     ///< for core Vulkan: "1.1" ... ; empty for an extension',
     '    size_t                        size;        ///< sizeof the structure',
     '    std::span<const FeatureMember> members;    ///< its VkBool32 members, in order', '};', '',
     '/// The VkStructureType of a feature structure, by its C type: kFeatureSType<VkPhysicalDeviceMeshShaderFeaturesEXT>.',
     '/// VkPhysicalDeviceFeatures, which has no sType of its own, travels inside VkPhysicalDeviceFeatures2: that is its type here.',
     'template <class S> inline constexpr VkStructureType kFeatureSType = VK_STRUCTURE_TYPE_MAX_ENUM;',
     'template <> inline constexpr VkStructureType kFeatureSType<VkPhysicalDeviceFeatures> = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;']
def guarded(macro, lines): return [f'#if defined({macro})'] + lines + ['#endif']
for n, st, e, v, ms, g in structs: L += guarded(guard_of(g, n), [f'template <> inline constexpr VkStructureType kFeatureSType<{n}> = {st};'])
L += ['', 'namespace FeatureTables', '{']
L.append('inline constexpr FeatureMember kVkPhysicalDeviceFeatures2[] = {')
for m in core10: L.append(f'    {{offsetof(VkPhysicalDeviceFeatures2, features) + offsetof(VkPhysicalDeviceFeatures, {m}), "{m}"}},')
L.append('};')
for n, st, e, v, ms, g in structs:
    if not ms: continue
    L += guarded(guard_of(g, n), [f'inline constexpr FeatureMember k{n}[] = {{'] + [f'    {{offsetof({n}, {m}), "{m}"}},' for m in ms] + ['};'])
L += ['} // namespace FeatureTables', '',
      '/// Every feature structure, VkPhysicalDeviceFeatures2 (Vulkan 1.0\'s features) first.',
      'inline constexpr FeatureStructInfo kFeatureStructs[] = {',
      '    {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, "VkPhysicalDeviceFeatures", "", "1.0", sizeof(VkPhysicalDeviceFeatures2), FeatureTables::kVkPhysicalDeviceFeatures2},']
for n, st, e, v, ms, g in structs:
    span = f'FeatureTables::k{n}' if ms else '{}'
    L += guarded(guard_of(g, n), [f'    {{{st}, "{n}", "{e}", "{v}", sizeof({n}), {span}}},'])
L += ['};', '', '} // namespace FRG::Devices', '']
open(f'{out}/FeatureStructs.hpp', 'w').write('\n'.join(L))
# ---- device extension commands ----
cmds = []
for c in reg.find('commands').findall('command'):
    if c.get('alias') or 'vulkan' not in c.get('api', 'vulkan').split(','): continue
    proto = c.find('proto'); name = proto.find('name').text
    o = origin_cmd.get(name)
    if o is None or o[0] != 'ext' or o[3] or o[2] != 'device': continue
    first = c.find('param').find('type').text
    if first not in ('VkDevice', 'VkQueue', 'VkCommandBuffer'): continue
    cmds.append((name, o[1]))
cmds.sort()
open(f'{out}/device_functions.txt', 'w').write('\n'.join(f'{n} {e}' for n, e in cmds) + '\n')
print(f'{len(structs) + 1} feature structures, {sum(len(s[4]) for s in structs) + len(core10)} members; {len(cmds)} device extension commands')
# ---- DeviceFunctions.hpp ----
D = ['/**', ' * @file    DeviceFunctions.hpp',
     ' * @brief   A device\'s extension functions, asked for once, by name.',
     ' * @details Core Vulkan\'s commands (1.0 to 1.4) come from the loader\'s library and are called directly. An',
     ' *          extension\'s commands do not: each must be asked for with vkGetDeviceProcAddr, and a function the',
     ' *          device does not have comes back null. DeviceFunctions asks for every one at once, after the device is',
     ' *          made, so an app writes `functions.vkCmdDrawMeshTasksEXT(cb, 1, 1, 1)`, and Require says plainly when',
     ' *          one is missing. Lesson 10 writes Load and Require.',
     ' *',
     ' *          The members and kDeviceFunctions are generated from the Vulkan registry (vk.xml) by the maintainer',
     ' *          bundle\'s gen_device_tables.py: every device-level command of an extension in vulkan_core.h. Each is',
     ' *          inside #ifdef of its extension\'s macro, so an older Vulkan header compiles it too, with fewer.',
     ' */', '#pragma once', '', '#include <Core/Result.hpp>', '', '#include <cstddef>', '#include <string_view>', '',
     '#include <vulkan/vulkan_core.h>', '', 'namespace FRG::Devices', '{', '',
     '/**', ' * @brief   Every device-level command an extension brings, as a function pointer: null until Load finds it.', ' */',
     'struct DeviceFunctions final', '{',
     '    /**',
     '     * @brief   Asks @p device for every function below, once, with vkGetDeviceProcAddr. One the device does not have',
     '     *          (its extension not enabled, or unknown to the driver) stays null.',
     '     * @par What must hold',
     '     * Every entry of kDeviceFunctions is asked for, by its name, and stored at its offset. Nothing is logged.',
     '     */',
     '    [[nodiscard]] static DeviceFunctions Load(VkDevice device);', '',
     '    /**',
     '     * @brief   Success if the function @p name ("vkCmdDrawMeshTasksEXT") was loaded. Otherwise an Error,',
     '     *          NotSupported: "vkCmdDrawMeshTasksEXT was not loaded: enable VK_EXT_mesh_shader on the device";',
     '     *          or, for a name not in the list, InvalidArgument: "vkFoo is not a device extension function".',
     '     * @par What must hold',
     '     * Not logged: the caller decides whether a missing function is a failure.',
     '     */',
     '    [[nodiscard]] Core::Result<void> Require(std::string_view name) const;', '',
     '    /// @brief How many of the functions below are not null.',
     '    [[nodiscard]] size_t LoadedCount() const noexcept;', '']
by_ext = {}
for n, e in cmds: by_ext.setdefault(e, []).append(n)
for e in sorted(by_ext):
    for n in by_ext[e]: D += [f'#if defined({guard_of(e, n)})', f'    PFN_{n} {n}{{nullptr}};', '#endif']
D += ['};', '',
      '/// One generated function: its name, the extension that brings it, and where DeviceFunctions keeps it.',
      'struct DeviceFunctionEntry final', '{', '    const char*      name;', '    std::string_view extension;',
      '    size_t           offset;   ///< offsetof(DeviceFunctions, the member of that name)', '};', '',
      '/// Every member of DeviceFunctions, in the order above.', 'inline constexpr DeviceFunctionEntry kDeviceFunctions[] = {']
for e in sorted(by_ext):
    for n in by_ext[e]: D += [f'#if defined({guard_of(e, n)})', f'    {{"{n}", "{e}", offsetof(DeviceFunctions, {n})}},', '#endif']
D += ['};', '', '} // namespace FRG::Devices', '']
open(f'{out}/DeviceFunctions.hpp', 'w').write('\n'.join(D))
