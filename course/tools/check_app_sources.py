#!/usr/bin/env python3
"""check_app_sources.py [--sources-only] [DIR ...] — an app uses no FRG_ macro and includes no standard header of its own.

Since 25 November 2026, Common/Std.hpp (through Framework/App.hpp) brings the standard headers an app uses,
App::LogCategory() is the app's log category, and Core::Call() checks a Vulkan call: no app needs a macro. Checked:
- the C++ code blocks of every Apps/*/README.md,
- the code blocks of every app lesson's page (lessons/NN-*.html where Apps/NNa exists),
- every .cpp and .hpp under each DIR given (the maintainers pass the reference apps and the lessons' app answers).
Under a DIR, only an app's own files count: answer/a/Source, answer/b/Source, or a reference app's NNa/Source, NNb/Source.
--sources-only checks the DIRs alone (the maintainers' app run, before the pages are rebuilt).
Prints each finding as file:line: text; exit 0 only if there are none.
"""
import html, re, sys
from pathlib import Path
from readpage import read_page

ROOT = Path(__file__).resolve().parent.parent
MACRO = re.compile(r'\bFRG_[A-Z][A-Z0-9_]*')
STD = re.compile(r'^\s*#\s*include\s*<([a-z_]+)>')   # a standard header: no dot, no slash


def scan(name, lines, first=1):
    found = []
    for i, line in enumerate(lines, first):
        if MACRO.search(line) or STD.match(line):
            found.append(f'{name}:{i}: {line.strip()}')
    return found


def readme_blocks(p):
    found, text = [], read_page(p).splitlines()
    inside = False
    for i, line in enumerate(text, 1):
        if line.startswith('```'):
            inside = line.strip() in ('```cpp', '```c++') if not inside else False
            continue
        if inside: found += scan(str(p.relative_to(ROOT)), [line], i)
    return found


def page_blocks(p):
    found, s = [], read_page(p)
    for m in re.finditer(r'<pre[^>]*>(.*?)</pre>', s, re.S):
        code = html.unescape(re.sub(r'<[^>]+>', '', m.group(1)))
        line0 = s.count('\n', 0, m.start()) + 1
        found += scan(str(p.relative_to(ROOT)), code.splitlines(), line0)
    return found


def app_file(p):
    """An app's own source: a lesson's answer/a or answer/b, or a reference app's NNa or NNb."""
    return re.search(r'/answer/[ab]/Source/|/\d+[ab]/Source/', p.as_posix()) is not None


def main(args):
    sources_only = '--sources-only' in args
    dirs = [a for a in args if a != '--sources-only']
    found, readmes, pages = [], [], []
    if not sources_only:
        readmes = sorted(ROOT.glob('Apps/*/README.md'))
        for p in readmes: found += readme_blocks(p)
        apps = {d.name[:-1] for d in ROOT.glob('Apps/*a') if d.is_dir()}
        pages = [p for p in sorted(ROOT.glob('lessons/*.html')) if p.name.split('-')[0] in apps]
        for p in pages: found += page_blocks(p)
    files = 0
    for d in dirs:
        for p in sorted(Path(d).rglob('*.[ch]pp')):
            if not app_file(p.resolve()): continue
            files += 1
            found += scan(str(p), read_page(p).splitlines())
    for f in found: print(f'  {f}')
    print(f'app sources: {len(found)} findings in {len(readmes)} READMEs, {len(pages)} app pages and {files} source files')
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
