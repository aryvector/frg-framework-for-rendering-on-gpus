#!/usr/bin/env python3
"""Checks that every engine name the app READMEs and lesson pages mention exists in the engine's headers, and is public.

Found necessary by Lesson 119's reference app: its README named AddStage (private), AddGeneral (really AddGeneralGroup), and
Stages(), Groups(), MaxRecursionDepth() (none exist) — an older builder. Three kinds of mention are checked:
  qualified   Class::Name, Class an engine class — Name must be a public member of it
  method      .Name( — Name must be a public member of some engine class
  bare        a code span that is one PascalCase name, perhaps with () — it must be a public engine name, or defined in a course
              shader or in the page's own code, or listed in tools/api_names_allow.txt with the reason it is not the engine's
Names in capitals (macros, constants) and Vulkan's own (Vk..., vk...) are left alone.
Usage: check_api_names.py [--list]      exit 1 if anything is flagged
"""
import glob, html, os, re, sys, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def read_page(path):
    """path's text. While lesson.py replaces a page, Windows refuses to open it for a moment (PermissionError): try
    again, for up to 10 s."""
    for i in range(50):
        try: return open(path).read()
        except PermissionError:
            if i == 49: raise
            time.sleep(0.2)

def strip_comments(t):
    t = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), t, flags=re.S)
    return re.sub(r'//[^\n]*', '', t)

def index_headers():
    public, private, classes, members_of = set(), set(), set(), {}
    for path in sorted(glob.glob(os.path.join(ROOT, 'frg/include/*/*.hpp'))):
        text = strip_comments(open(path).read())
        stack = []                                     # (name, depth at open, access)
        depth = 0
        for line in text.split('\n'):
            m = re.match(r'\s*(template\s*<[^>]*>\s*)?(class|struct)\s+(\w+)\b[^;]*$', line)
            if m and '(' not in line:
                name = m.group(3)
                classes.add(name); public.add(name); members_of.setdefault(name, set())
                stack.append([name, depth, 'private' if m.group(2) == 'class' else 'public', False])
            a = re.match(r'\s*(public|private|protected)\s*:', line)
            if a and stack: stack[-1][2] = a.group(1)
            inside = stack[-1] if stack and depth > stack[-1][1] else None
            for n in re.findall(r'\b([A-Za-z_]\w*)\s*\(', line):
                if inside:
                    # protected is what an app's own class (derived from App) uses: as public to a page
                    (public if inside[2] in ('public', 'protected') else private).add(n)
                    if inside[2] in ('public', 'protected'): members_of[inside[0]].add(n)
                else: public.add(n)
            for n in re.findall(r'\b(\w+)\s*(?:\{[^}]*\}|=[^;,]*)?\s*[;,]\s*(?://.*)?$', line):   # fields, enumerators
                if inside and inside[2] in ('public', 'protected'): public.add(n); members_of[inside[0]].add(n)
                elif not inside: public.add(n)
            for n in re.findall(r'enum\s+class\s+(\w+)', line): public.add(n)
            for n in re.findall(r'\{\s*([A-Z]\w*(?:\s*,\s*[A-Z]\w*)*)\s*\}', line):              # one-line enums
                for e in re.split(r'\s*,\s*', n): public.add(e)
            for n in re.findall(r'using\s+(\w+)\s*=', line): public.add(n)
            opens, closes = line.count('{'), line.count('}')
            depth += opens - closes
            while stack and depth <= stack[-1][1] and closes: stack.pop()
    return public, private - public, classes, members_of

def shader_definitions():
    defined = set()
    for ext in ('comp', 'frag', 'vert', 'rgen', 'rchit', 'rmiss', 'rahit', 'rint', 'rcall', 'mesh', 'task', 'geom', 'tesc', 'tese', 'glsl'):
        for path in glob.glob(os.path.join(ROOT, f'**/*.{ext}'), recursive=True):
            defined |= set(re.findall(r'\b[\w<>]+\s+([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{', open(path, errors='replace').read()))
    return defined

def documents():
    # one entry per file: on a case-insensitive disk (Windows) 'apps/*' also finds Apps/, so 'Apps/' is kept
    readmes = {os.path.normcase(f): f for f in glob.glob(os.path.join(ROOT, 'apps/*/README.md')) + glob.glob(os.path.join(ROOT, 'Apps/*/README.md'))}
    for path in sorted(readmes.values()):
        t = open(path).read()
        yield path, re.findall(r'```[a-z]*\n(.*?)```', t, re.S) + re.findall(r'`([^`\n]+)`', re.sub(r'```.*?```', '', t, flags=re.S))
    for path in sorted(glob.glob(os.path.join(ROOT, 'lessons/*.html'))):
        t = read_page(path)
        yield path, [html.unescape(re.sub(r'<[^>]+>', '', x)) for x in re.findall(r'<code[^>]*>(.*?)</code>', t, re.S)]

def main():
    public, private, classes, members_of = index_headers()
    shaders = shader_definitions()
    # Other vocabularies, recognised by rule rather than listed: SPIR-V instructions (OpTraceRayKHR), extension names and built-ins
    # (EmitMeshTasksEXT), and the course's own scripts (RunApps).
    scripts = {os.path.splitext(os.path.basename(f))[0] for f in glob.glob(os.path.join(ROOT, '**/*.bat'), recursive=True) + glob.glob(os.path.join(ROOT, '**/*.sh'), recursive=True)}
    other = lambda n: bool(re.match(r'Op[A-Z]', n)) or bool(re.search(r'(KHR|EXT|NV|AMD|ARB|KHX|INTEL|QCOM)$', n)) or n in scripts
    # Allowed: 'page name reason' — the page a path under the course (or * for any), the name as flagged, and why it is not the engine's.
    allowed = set()
    allow_path = os.path.join(ROOT, 'tools/api_names_allow.txt')
    if os.path.exists(allow_path):
        for line in open(allow_path):
            line = line.strip()
            if not line or line.startswith('#'): continue
            parts = line.split(None, 2)
            if len(parts) < 3: sys.exit(f"api_names_allow.txt: every entry needs a page, a name and a reason: {line}")
            allowed.add((parts[0], parts[1]))
    allow = set()
    all_members = set().union(*members_of.values())
    flagged = []
    for path, spans in documents():
        doc_defs = set()
        for s in spans: doc_defs |= set(re.findall(r'\b[\w:<>&*]+\s+([A-Za-z_]\w*)\s*\([^;{]*\)\s*(?:const\s*)?\{', s))
        known = lambda n: n in public or n in shaders or n in doc_defs or n in allow or other(n)
        seen = set()
        def flag(kind, name, why):
            rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
            if (rel, name) in allowed or ('*', name) in allowed: return
            if (kind, name) not in seen: seen.add((kind, name)); flagged.append((rel, kind, name, why))
        for s in spans:
            for cls, mem in re.findall(r'\b([A-Z]\w+)::([A-Za-z_]\w*)', s):
                if cls in classes and mem not in members_of.get(cls, set()) and mem != cls and mem not in allow and not mem.isupper():
                    flag('qualified', f'{cls}::{mem}', 'private' if mem in private else 'not a member')
            for mem in re.findall(r'(?<![\w>])\.\s*([A-Z]\w*)\s*\(', s):
                if mem not in all_members and not mem.isupper() and mem not in shaders and mem not in doc_defs and mem not in allow and not other(mem):
                    flag('method', f'.{mem}(', 'private' if mem in private else 'no engine class has it')
            b = re.fullmatch(r'\s*([A-Z][a-z]\w*)\s*(?:\(\s*\))?\s*', s)
            if b and not b.group(1).startswith('Vk') and not known(b.group(1)):
                flag('bare', b.group(1), 'private' if b.group(1) in private else 'not an engine name')
    for p, kind, name, why in flagged: print(f"  {p}: {kind} {name} — {why}")
    print(f"  engine names indexed: {len(public)} public, {len(private)} private only; mentions flagged: {len(flagged)}")
    return 1 if flagged else 0

if __name__ == '__main__':
    sys.exit(main())
