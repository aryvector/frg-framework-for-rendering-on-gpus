"""vuidcheck.py VUID... | NN... | --selftest
Checks VUIDs against this machine's Vulkan SDK 1.4.357 (Windows): the registry, validusage.json, which holds every rule
with its text, and the installed validation layer, VkLayer_khronos_validation.dll, whose VUID strings are the ones it
can report. A VUID in the registry but not in the layer is a real rule that no run here can show; one in neither is
stale (renamed or dropped): the 1.4.357 VUIDs with the same number are listed, as the likely new name.
  VUID-...   each VUID: registry yes/no, layer yes/no, its registry text, and same-number VUIDs when it is missing.
  NN         every VUID a lesson cites: lesson.md, diagrams.py, renders/ and answer/ in the bundle, the bundle's
             fixits/NN[a-z]/, and the course's frg/tests/TestNN[A-Z]* and shader-specs/lessonNN.spec and
             lessonNN-*.spec; one line each, with where. NN is zero-padded (7 is 07); a lesson with no
             bundle/lessons/NN folder is an error.
A VUID is found whole only: VUID-, then at least two parts joined by '-', quoted or not. One a program joins from parts
("VUID-X-image-" + ...) and one shortened in prose (`-usage-08931` after the full name) are NOT checked.
Exit code 1 if any VUID is missing from the registry or any lesson folder is missing, else 0.
Until 6 December 2026 (Linux) this compared the 1.4.357 registry with layer 1.3.275's, because pages quoted messages
from Ubuntu's layer 1.3.275. Every run is now made with 1.4.357 (W8), so the comparison is registry against layer."""
import json, re, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent / 'endcheck'))
from endcheck import as_text      # UTF-16 (BOM), UTF-8 or cp1252: PowerShell's '>' writes UTF-16 (AUDIT-TOOLS 6)
from frgpaths import COURSE_DIR, REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

SDK = Path('C:/VulkanSDK/1.4.357.0')
REGISTRY = SDK / 'share/vulkan/registry/validusage.json'
LAYER = SDK / 'Bin/VkLayer_khronos_validation.dll'
BUNDLE = Path(REF_DIR)
COURSE = Path(COURSE_DIR)
# not one a program joins from parts ("VUID-X-image-" + ...): the '-' right after it; a quoted whole one is found
VUID = re.compile(r'VUID-[A-Za-z0-9_]+(?:-[A-Za-z0-9_]+)+(?![-A-Za-z0-9_])')
TEXT = {'.md', '.py', '.cpp', '.hpp', '.h', '.out', '.txt', '.spec', '.glsl', '.frag', '.vert', '.comp', '.mesh', '.task'}


def load_registry(path=REGISTRY):
    """{vuid: text, tags stripped} from a validusage.json."""
    ids = {}
    def walk(o):
        if isinstance(o, dict):
            if 'vuid' in o: ids[o['vuid']] = re.sub(r'<[^>]+>', '', o.get('text', ''))
            for v in o.values(): walk(v)
        elif isinstance(o, list):
            for v in o: walk(v)
    walk(json.loads(Path(path).read_text(encoding='utf-8')))
    return ids


def load_layer(path=LAYER):
    """Every VUID string in the layer's binary."""
    return {m.decode() for m in re.findall(rb'VUID-[A-Za-z0-9_]+(?:-[A-Za-z0-9_]+)+', Path(path).read_bytes())}


def same_number(vuid, reg):
    num = vuid.rsplit('-', 1)[-1]
    return [k for k in reg if k.endswith('-' + num)] if num.isdigit() else []


def lesson_files(nn, bundle=BUNDLE, course=COURSE):
    """Lesson nn's files (nn zero-padded here), or None when the bundle has no lessons/NN folder."""
    nn = f'{int(nn):02d}'
    les = bundle / 'lessons' / nn
    if not les.is_dir(): return None
    files = [les / 'lesson.md', les / 'diagrams.py']
    for d in [les / 'renders', les / 'answer', *sorted((bundle / 'fixits').glob(nn + '[a-z]'))]:
        files += sorted(p for p in d.rglob('*') if p.is_file())
    files += sorted((course / 'frg/tests').glob(f'Test{nn}[A-Z]*'))
    sp = course / 'shader-specs'
    files += sorted(sp.glob(f'lesson{nn}.spec')) + sorted(sp.glob(f'lesson{nn}-*.spec'))
    return [p for p in files if p.is_file() and p.suffix.lower() in TEXT]


def cited(files):
    """{vuid: ['file:line', ...]} for every VUID in the files."""
    where = {}
    for p in files:
        for i, line in enumerate((as_text(p.read_bytes()) or '').splitlines(), 1):
            for v in dict.fromkeys(VUID.findall(line)):          # a line naming one VUID twice is one place
                where.setdefault(v, []).append(f'{p}:{i}')
    return where


def yn(b): return 'yes' if b else 'NO'


def report_vuids(vuids, reg, layer):
    missing = 0
    for v in vuids:
        print(f'{v}\n  registry 1.4.357: {yn(v in reg)}   layer 1.4.357: {yn(v in layer)}')
        if v in reg: print('  text:', reg[v][:300])
        else:
            missing += 1
            for k in same_number(v, reg)[:3]: print('  same number in 1.4.357:', k, '|', reg[k][:200])
    return missing


def report_lesson(nn, reg, layer):
    nn = f'{int(nn):02d}'
    files = lesson_files(nn)
    if files is None:
        print(f'== Lesson {nn}: ERROR, no folder {BUNDLE / "lessons" / nn}')
        return 1
    where = cited(files)
    print(f'== Lesson {nn}: {len(where)} VUIDs in {len(files)} files')
    missing = nolayer = 0
    for v in sorted(where):
        r, l = v in reg, v in layer
        missing += not r; nolayer += r and not l
        locs = ', '.join(w.replace('\\', '/') for w in where[v][:3]) + (f' (+{len(where[v]) - 3})' if len(where[v]) > 3 else '')
        hint = '' if r else '  same number: ' + (', '.join(same_number(v, reg)[:3]) or 'none')
        print(f'  {v}: registry {yn(r)}, layer {yn(l)}  [{locs}]{hint}')
    print(f'  not in the registry: {missing}; in the registry but not in the layer: {nolayer}')
    return missing


def selftest():
    import tempfile
    reg, layer = load_registry(), load_layer()
    assert len(reg) > 10000 and len(layer) > 10000, (len(reg), len(layer))
    v = 'VUID-VkShaderModuleCreateInfo-pCode-08740'                     # Lessons 39 and 40
    assert v in reg and v in layer and 'capabilit' in reg[v], reg.get(v)
    assert 'VUID-VkImageViewCreateInfo-image-01762' not in reg           # VUID-TODO.md: 48's, replaced by image-12397
    assert 'VUID-VkDescriptorImageInfo-imageLayout-00344' not in reg     # VUID-TODO.md: 58's, moved to vkCmdDraw*
    assert 'VUID-vkCmdDraw-imageLayout-00344' in same_number('VUID-VkDescriptorImageInfo-imageLayout-00344', reg)
    with tempfile.TemporaryDirectory() as t:
        p = Path(t) / 'page.md'
        p.write_text('fine VUID-VkShaderModuleCreateInfo-pCode-08740.\nstale `VUID-VkImageViewCreateInfo-image-01762`\n'
                     '"(VUID-VkImageViewCreateInfo-image-" + (a ? "06723)" : "06728)")\n'
                     '{X, "VUID-VkImageViewCreateInfo-usage-08931"},   // 50\'s FormatSupport.cpp: quoted, whole\n'
                     'the same rule, `-usage-08931`, shortened: not checked\n')
        w = cited([p])
        assert set(w) == {v, 'VUID-VkImageViewCreateInfo-image-01762', 'VUID-VkImageViewCreateInfo-usage-08931'}, w
        assert w['VUID-VkImageViewCreateInfo-image-01762'] == [f'{p}:2'], w
        assert w['VUID-VkImageViewCreateInfo-usage-08931'] == [f'{p}:4'], w
        p16 = Path(t) / 'run.out'                                        # PowerShell 5.1's '>': UTF-16LE with a BOM
        p16.write_text('x\nsaw VUID-VkShaderModuleCreateInfo-pCode-08740\n', encoding='utf-16')
        assert cited([p16]) == {v: [f'{p16}:2']}, cited([p16])
        # a lesson's files: its own only (Test10X, not Test100X; lesson10.spec and lesson10-x.spec, not lesson100.spec),
        # the number zero-padded (7 reads 07's), and no folder is None
        B, C = Path(t) / 'b', Path(t) / 'c'
        for f in ('b/lessons/07/lesson.md', 'b/lessons/10/lesson.md', 'b/lessons/100/lesson.md', 'b/fixits/10a/page.md',
                  'b/fixits/100a/page.md', 'c/frg/tests/Test07Shader.cpp', 'c/frg/tests/Test78Robust.cpp',
                  'c/frg/tests/Test10Creation.cpp', 'c/frg/tests/Test100Dynamic.cpp', 'c/shader-specs/lesson10.spec',
                  'c/shader-specs/lesson10-x.spec', 'c/shader-specs/lesson100.spec', 'c/shader-specs/lesson07.spec'):
            (Path(t) / f).parent.mkdir(parents=True, exist_ok=True); (Path(t) / f).write_text('x\n')
        names = lambda nn: sorted(p.relative_to(t).as_posix() for p in lesson_files(nn, B, C))
        assert names('10') == ['b/fixits/10a/page.md', 'b/lessons/10/lesson.md', 'c/frg/tests/Test10Creation.cpp',
                               'c/shader-specs/lesson10-x.spec', 'c/shader-specs/lesson10.spec'], names('10')
        assert names('7') == names('07') == ['b/lessons/07/lesson.md', 'c/frg/tests/Test07Shader.cpp',
                                             'c/shader-specs/lesson07.spec'], names('7')
        assert lesson_files('12', B, C) is None
    assert report_lesson('999', reg, layer) == 1                        # no folder: an error, not "0 VUIDs"
    print('selftest ok')


if __name__ == '__main__':
    args = sys.argv[1:]
    if args == ['--selftest']: selftest(); sys.exit(0)
    if not args: sys.exit(__doc__)
    reg, layer = load_registry(), load_layer()
    bad = 0
    for a in args:
        bad += report_lesson(a, reg, layer) if a.isdigit() else report_vuids([a], reg, layer)
    sys.exit(1 if bad else 0)
