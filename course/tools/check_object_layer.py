#!/usr/bin/env python3
"""The closing guard for the object layer: every public function in its headers is (T) called by some test, and (D) named on a
lesson page or commented where it is declared.

Found necessary on 28 September: 140 object-layer functions were named on no lesson page, and none were tested, because no test ever
created a Vulkan object. Item 6 fixed both, lesson by lesson; this keeps it fixed.

(T) is measured, not guessed: every test file is compiled against the course's own headers, as a learner's build compiles it, and the
engine functions its object calls are read from the undefined symbols (dumpbin /symbols; cl, as TestEngine.bat). A function defined inline in its header never becomes an
undefined symbol; for those alone the test sources are searched for the name.
The headers are the ones docs/OBJECT-LAYER-PLAN.md lists.  Usage: check_object_layer.py [--list]    exit 1 if anything is reported
"""
import concurrent.futures as cf, glob, html, os, re, shutil, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import msvc
from readpage import read_page

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FRG = os.path.join(ROOT, 'frg')
MODULES = {os.path.basename(d) for d in glob.glob(os.path.join(FRG, 'include', '*')) if os.path.isdir(d)}

def headers():
    plan = open(os.path.join(ROOT, 'docs/OBJECT-LAYER-PLAN.md'), encoding='utf-8').read()
    # The plan names headers by file name; on disk each sits in its module folder, include/<Module>/X.hpp.
    on_disk = {os.path.basename(p): p for p in glob.glob(os.path.join(FRG, 'include', '*', '*.hpp'))}
    return sorted(on_disk[h] for h in set(re.findall(r'`(\w+\.hpp)`', plan)) if h in on_disk)

def public_functions(h):
    """(class or '', name, declaration line, the line before it) for every public function the header declares."""
    raw = open(h, encoding='utf-8').read().split('\n')
    out, stack, depth, in_block = [], [], 0, False
    for n, line in enumerate(raw):
        code = re.sub(r'//.*', '', line)
        if '/*' in code and '*/' not in code: in_block = True
        if in_block:
            if '*/' in line: in_block = False
            continue
        m = re.match(r'\s*(class|struct)\s+(\w+)\b[^;]*$', code)
        if m and '(' not in code: stack.append([m.group(2), depth, 'private' if m.group(1) == 'class' else 'public'])
        a = re.match(r'\s*(public|private|protected)\s*:', code)
        if a and stack: stack[-1][2] = a.group(1)
        inside = stack[-1] if stack and depth > stack[-1][1] else None
        if not inside or inside[2] == 'public':
            for name in re.findall(r'\b([A-Z][A-Za-z0-9]+)\s*\(', code):
                owner = inside[0] if inside else ''
                if name == owner or re.search(r'(?:class|struct|enum)\s+' + name + r'\b', '\n'.join(raw)): continue
                if re.search(r'=\s*(delete|default)\s*;', code): continue
                out.append((owner, name, line, raw[n - 1] if n else ''))
        depth += code.count('{') - code.count('}')
        while stack and depth <= stack[-1][1] and '}' in code: stack.pop()
    seen, unique = set(), []
    for o in out:
        if (o[0], o[1]) not in seen: seen.add((o[0], o[1])); unique.append(o)
    return unique

def called_by_tests():
    tests = sorted(glob.glob(os.path.join(FRG, 'tests', 'Test*.cpp')))
    env = msvc.env()
    if env is None: sys.exit(1)
    work = tempfile.mkdtemp(prefix='frg_guard_')
    define, _ = msvc.shaderc()
    def compile_one(f):
        o = os.path.join(work, os.path.basename(f) + '.obj')
        r = subprocess.run([msvc.tool('cl'), *msvc.TEST_FLAGS, *define, *msvc.includes(), '/c', f, '/Fo' + o],
                           capture_output=True, text=True, errors='replace', env=env)
        if r.returncode: sys.exit(f"  {os.path.basename(f)} does not compile:\n{r.stdout[-800:]}")
        return o
    with cf.ThreadPoolExecutor(os.cpu_count() or 8) as ex: objects = list(ex.map(compile_one, tests))
    # dumpbin names each undefined symbol decorated, then readable: "UNDEF ... External | ?X@@... (public: int __cdecl FRG::...(...))"
    if os.name == 'nt': dump = subprocess.run([msvc.tool('dumpbin'), '/nologo', '/symbols', *objects], capture_output=True, text=True, errors='replace', env=env).stdout
    else:   # nm's lines, "U FRG::...(...)", written as dumpbin's
        dump = subprocess.run(['nm', '-uC', *objects], capture_output=True, text=True, errors='replace').stdout
        dump = re.sub(r'(?m)^ +U (?=FRG::)', ' UNDEF External __cdecl ', dump.replace('[abi:cxx11]', ''))
    shutil.rmtree(work, ignore_errors=True)
    called = set()
    for line in dump.splitlines():
        if ' UNDEF ' not in line or 'External' not in line: continue
        m = re.search(r'__cdecl (FRG::.*?)\(', line)      # the function's qualified name, after its return type
        if not m: continue
        sym = m.group(1)
        parts = [p for p in re.split(r'::(?![^<]*>)', sym) if p]
        # FRG::<Module>::[Class::]name: the module namespace is no class (the FRG edition's namespaces, 13 Nov).
        parts = parts[1:]
        if parts and parts[0] in MODULES: parts = parts[1:]
        if parts: called.add((re.sub(r'<.*', '', parts[-2]) if len(parts) >= 2 else '', parts[-1]))
    sources = '\n'.join(open(t, encoding='utf-8').read() for t in tests + glob.glob(os.path.join(FRG, 'tests', '*.hpp')))
    return called, sources

def main():
    pages = '\n'.join(html.unescape(re.sub(r'<[^>]+>', ' ', read_page(p, encoding='utf-8'))) for p in glob.glob(os.path.join(ROOT, 'lessons', '*.html')))
    called, sources = called_by_tests()
    untested, untaught, total = [], [], 0
    for h in headers():
        for owner, name, decl, before in public_functions(h):
            total += 1
            tested = (owner, name) in called or ('', name) in called or bool(re.search(r'[.>:]\s*' + name + r'\s*\(|\b' + name + r'\s*\(', sources)) and not (owner, name) in called
            # a symbol-level miss is decisive for out-of-line functions; the text search only stands in for inline ones
            # Create is reached through its builder: the contracts say Build is Create(desc_).
            if name == 'Create' and owner and (owner + 'Builder', 'Build') in called: called.add((owner, name))
            if (owner, name) not in called and ('', name) not in called:
                inline = '{' in decl or 'constexpr' in decl or 'inline' in decl
                tested = inline and bool(re.search(r'\b' + name + r'\s*\(', sources))
            commented = '///' in decl or before.strip().startswith('///') or before.strip().endswith('*/') or before.strip().startswith('*')
            named = bool(re.search(r'\b' + name + r'\b', pages))
            who = f"{os.path.relpath(h, os.path.join(FRG, 'include'))} · {owner + '::' if owner else ''}{name}"
            if not tested: untested.append(who)
            if not (named or commented): untaught.append(who)
    print(f"  object layer: {total} public functions in {len(headers())} headers; not called by any test: {len(untested)}; neither named on a page nor commented: {len(untaught)}")
    if '--list' in sys.argv or untested or untaught:
        for w in untested[:400]: print(f"    untested   {w}")
        for w in untaught[:400]: print(f"    untaught   {w}")
    return 1 if (untested or untaught) else 0

if __name__ == '__main__':
    sys.exit(main())
