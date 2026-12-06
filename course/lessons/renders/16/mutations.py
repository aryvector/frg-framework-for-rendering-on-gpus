# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 16's mutations: each one a change to the reference engine's Lesson 16 code, the mistake a rule on the page
names. Test16Mapped.cpp catches the mistakes the page calls caught; the ones marked (passes) are those the page says no
test on the course's machine can see (its memory is all coherent: Step 5). Under a mutation's line, indented, any
output lines it names.
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 16 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count). Written 13
November (FRG), on the pattern of Lesson 15's; moved to Windows on 3 December."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first


def pad(a, b):
    """b, with blank lines added so it has as many lines as a: the lines after it keep their numbers."""
    return b + '\n' * max(0, a.count('\n') - b.count('\n'))


FLUSH = 'Result<void> MemoryAllocator::Flush(const Allocation& a, VkDeviceSize offset, VkDeviceSize size) const {\n'
OWNED = '    if (!device_ || a.blockIndex >= blocks_.size() || !a.memory || blocks_[a.blockIndex].memory != a.memory)\n        return Error(ErrorCode::InvalidArgument, "the allocation is not one of this allocator\'s");\n'
BLK = '    const Block& blk = blocks_[a.blockIndex];\n'
MAPPED = '    if (!a.mapped) return Error(ErrorCode::InvalidArgument, "the allocation is not mapped: there is nothing to flush or invalidate");\n'
BOUNDS = '    if (offset > a.size || (size != VK_WHOLE_SIZE && size > a.size - offset))\n        return Error(ErrorCode::InvalidArgument, "the range runs past the allocation\'s end");\n'
BYTES = '    const VkDeviceSize bytes = size == VK_WHOLE_SIZE ? a.size - offset : size;\n'
EARLY = '    if (IsCoherent(a) || bytes == 0u) return {};          // nothing to do, and no call\n'
FLUSH_BODY = FLUSH + OWNED + BLK + MAPPED + BOUNDS + BYTES + EARLY
BUF_FLUSH = 'Result<void> Buffer::Flush(VkDeviceSize offset, VkDeviceSize size) const {\n    if (!allocator_) return Error(ErrorCode::InvalidArgument, "this buffer owns no memory");\n    if (offset > size_ || (size != VK_WHOLE_SIZE && size > size_ - offset)) return Error(ErrorCode::InvalidArgument, "the range runs past the buffer\'s end");\n    return allocator_->Flush(allocation_, offset, size == VK_WHOLE_SIZE ? size_ - offset : size);'
# (name, [(search, replacement), ...], regex of output lines to show under the result)
M = [
    # Step 9: MappedAlignment
    ('alignment: the atom for coherent memory too',
     [('    const bool needsAtoms = (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) && !(properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);\n',
       '    const bool needsAtoms = (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0u;\n')], None),
    ('alignment: the atom for memory the CPU cannot map',
     [('    const bool needsAtoms = (properties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) && !(properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);\n',
       '    const bool needsAtoms = !(properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);\n')], None),
    ('alignment: the atom, not the larger of the two',
     [('    return needsAtoms ? std::max(alignment, atomSize) : alignment;\n', '    return needsAtoms ? atomSize : alignment;\n')], None),
    # Step 10: MakeMappedRange
    ('range: the memory not set',
     [('VkMappedMemoryRange r{}; r.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE; r.memory = memory;\n',
       'VkMappedMemoryRange r{}; r.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE; (void)memory;\n')], None),
    ('range: an atom of 0 divided by',
     [('    const VkDeviceSize atom = atomSize ? atomSize : 1u;\n    VkMappedMemoryRange r{};', '    const VkDeviceSize atom = atomSize;\n    VkMappedMemoryRange r{};')],
     r'(?i)crash|exception|violation|divide|0xc0'),
    ('range: the offset not rounded down',
     [('    r.offset = offset / atom * atom;                                            // down to an atom\n',
       '    r.offset = offset;\n')], None),
    ('range: VK_WHOLE_SIZE asked before the offset',
     [('    if (offset >= memorySize) { r.size = 0u; return r; }                        // nothing of the memory is in range\n    if (size == VK_WHOLE_SIZE) { r.size = VK_WHOLE_SIZE; return r; }\n',
       '    if (size == VK_WHOLE_SIZE) { r.size = VK_WHOLE_SIZE; return r; }\n    if (offset >= memorySize) { r.size = 0u; return r; }\n')], None),
    ('range: VK_WHOLE_SIZE rounded as a number',
     [('    if (size == VK_WHOLE_SIZE) { r.size = VK_WHOLE_SIZE; return r; }\n    const VkDeviceSize end', '    const VkDeviceSize end')], None),
    ('range: the end not stopped at the memory\'s end',
     [('    const VkDeviceSize end = size > memorySize - offset ? memorySize : offset + size;\n',
       '    const VkDeviceSize end = offset + size;\n')], None),
    ('range: the rounded end not stopped at the memory\'s end',
     [('roundedEnd = atom - rest > memorySize - end ? memorySize : end + (atom - rest);', 'roundedEnd = end + (atom - rest);')], None),
    ('range: rounded up by adding atom - 1',
     [('    VkDeviceSize roundedEnd = end;                                              // up to an atom, or the memory\'s end\n    if (const VkDeviceSize rest = end % atom; rest != 0u) roundedEnd = atom - rest > memorySize - end ? memorySize : end + (atom - rest);\n',
       '    VkDeviceSize roundedEnd = (end + atom - 1u) / atom * atom;\n    if (roundedEnd > memorySize) roundedEnd = memorySize;\n')], None),
    ('range: an end on an atom moved up a whole atom',
     [('    if (const VkDeviceSize rest = end % atom; rest != 0u) roundedEnd =', '    if (const VkDeviceSize rest = end % atom; true) roundedEnd =')], None),
    ('range: the size rounded up from the offset asked',
     [('    r.size = roundedEnd - r.offset;\n    return r;\n', '    r.size = (roundedEnd - offset + atom - 1u) / atom * atom;\n    return r;\n')], None),
    # Step 11: Allocate
    ('allocate: the alignment not raised to the atom (passes)',
     [('            align = std::max(align, device_->Properties().limits.nonCoherentAtomSize);\n', '            (void)align;\n')], None),
    ('allocate: the block\'s flags not kept',
     [('    b.properties = mem.memoryTypes[*typeIndex].propertyFlags;      // kept, so IsCoherent asks no one (Lesson 16)\n', '')], None),
    # Step 12: IsCoherent, Flush, Invalidate
    ('ownership: the block index alone',
     [(FLUSH + OWNED, FLUSH + OWNED.replace(' || blocks_[a.blockIndex].memory != a.memory)', ')'))], None),
    ('coherent: no ownership check',
     [('    if (!device_ || a.blockIndex >= blocks_.size() || !a.memory || blocks_[a.blockIndex].memory != a.memory) return false;\n    return (blocks_[a.blockIndex].properties',
       '    if (a.blockIndex >= blocks_.size()) return false;\n    return (blocks_[a.blockIndex].properties')], None),
    ('coherent: the property not tested',
     [('    return (blocks_[a.blockIndex].properties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0u;\n',
       '    return false;\n')], None),
    ('flush: an allocation not mapped not refused (passes)',
     [(FLUSH + OWNED + BLK + MAPPED, FLUSH + OWNED + BLK)], None),
    ('flush: the bounds not checked',
     [(FLUSH + OWNED + BLK + MAPPED + BOUNDS, FLUSH + OWNED + BLK + MAPPED)], None),
    ('flush: the bounds as one sum (passes)',
     [(FLUSH + OWNED + BLK + MAPPED + BOUNDS,
       FLUSH + OWNED + BLK + MAPPED + '    if (size != VK_WHOLE_SIZE ? offset + size > a.size : offset > a.size)\n        return Error(ErrorCode::InvalidArgument, "the range runs past the allocation\'s end");\n')], None),
    ('flush: VK_WHOLE_SIZE handed on (passes)',
     [(FLUSH_BODY, FLUSH_BODY.replace(BYTES, '    const VkDeviceSize bytes = size;\n'))], None),
    ('flush: coherent memory flushed anyway (passes)',
     [(FLUSH_BODY, FLUSH_BODY.replace(EARLY, '    if (bytes == 0u) return {};\n'))], None),
    ('flush: 0 bytes flushed anyway (passes)',
     [(FLUSH_BODY, FLUSH_BODY.replace(EARLY, '    if (IsCoherent(a)) return {};\n'))], None),
    # Step 13: Buffer::Flush and Invalidate
    ('buffer: no allocator not refused',
     [(BUF_FLUSH, BUF_FLUSH.replace('    if (!allocator_) return Error(ErrorCode::InvalidArgument, "this buffer owns no memory");\n', ''))],
     r'(?i)crash|exception|violation|0xc0'),
    ('buffer: the bounds left to the allocator (passes)',
     [(BUF_FLUSH, BUF_FLUSH.replace('    if (offset > size_ || (size != VK_WHOLE_SIZE && size > size_ - offset)) return Error(ErrorCode::InvalidArgument, "the range runs past the buffer\'s end");\n', ''))], None),
    ('buffer: VK_WHOLE_SIZE handed to the allocator (passes)',
     [(BUF_FLUSH, BUF_FLUSH.replace('size == VK_WHOLE_SIZE ? size_ - offset : size);', 'size);'))], None),
    ('buffer: Invalidate flushes (passes)',
     [('    return allocator_->Invalidate(allocation_, offset, size == VK_WHOLE_SIZE ? size_ - offset : size);\n',
       '    return allocator_->Flush(allocation_, offset, size == VK_WHOLE_SIZE ? size_ - offset : size);\n')], None),
]


for name, pairs, _ in M:
    for a, b in pairs: assert REF.count(a) == 1, (name, REF.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut16-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '16'], cwd=W / 'frg', stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    stopped = False
    try:
        out, _ = p.communicate(timeout=LIMIT)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and every process it started
        stopped = True
        out, _ = p.communicate()
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, pairs, show) for i, (name, pairs, show) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for name, pairs, show in JOBS:
    text = REF
    for a, b in pairs: text = text.replace(a, pad(a, b))
    v, p, f, lines = run(text)
    print(f'{name:56s} {v} {p}  {f}', flush=True)
    if os.environ.get('SHOWALL'): show = '.'
    if v == 'NO COUNT': show = show or '.'
    if p.startswith('the run crashed'): show = r'they crashed'
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
