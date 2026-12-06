#!/usr/bin/env python3
"""The catalogue pages: after each part, what the engine can do — each component, what it is for, an example of use.

    python3 tools/make_catalogues.py           write catalogues/part-N.html from tools/catalogue/partN.cpp
    python3 tools/make_catalogues.py --check   compile every example against the engine's headers, and fail if a page
                                               is out of date with its examples

The examples are real C++ that must compile, so a catalogue cannot show a call that does not exist: change an API and
the check fails until the catalogue is updated. Each component in partN.cpp is a block:

    /// @component GraphicsPipelineBuilder
    /// @lesson 21
    /// @header Pipelines/GraphicsPipelineBuilder.hpp
    /// @what One paragraph on what it is for, as many @what lines as it needs.
    ...code, with the lines to show between // [show] and // [/show]...
"""
import html, re, subprocess, sys, textwrap
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import msvc

ROOT = Path(__file__).resolve().parent.parent
SOURCES = ROOT / 'tools' / 'catalogue'
OUT = ROOT / 'catalogues'
MAX_WIDTH = 88        # characters the page's code panel shows without scrolling sideways


def components(source):
    text = source.read_text(encoding='utf-8')
    blocks = re.split(r'^/// @component ', text, flags=re.M)[1:]
    out = []
    for b in blocks:
        name = b.split('\n', 1)[0].strip()
        lesson = int(re.search(r'^/// @lesson (\d+)', b, re.M).group(1))
        header = re.search(r'^/// @header (\S+)', b, re.M).group(1)
        what = ' '.join(l.strip() for l in re.findall(r'^/// @what (.*)$', b, re.M))
        shown = [textwrap.dedent(m).strip('\n') for m in re.findall(r'^[ \t]*// \[show\]\n(.*?)^[ \t]*// \[/show\]', b, re.M | re.S)]
        if not shown: raise SystemExit(f'  {source.name}: {name} shows nothing — mark its lines with // [show] and // [/show]')
        code = '\n\n'.join(shown)
        long = [l for l in code.split('\n') if len(l) > MAX_WIDTH]
        if long: raise SystemExit(f'  {source.name}: {name} shows a line of {len(long[0])} characters — the page fits {MAX_WIDTH}: {long[0].strip()[:60]}')
        out.append({'name': name, 'lesson': lesson, 'header': header, 'what': what, 'code': code})
    return out


def part_title(n):
    m = re.search(rf'^## Part {n} · (.+)$', (ROOT / 'docs' / 'SYLLABUS.md').read_text(encoding='utf-8'), re.M)
    return m.group(1).strip() if m else ''


def lesson_page(n):
    found = sorted((ROOT / 'lessons').glob(f'{n:02d}-*.html'))
    return found[0].name if found else None


def page(n, items):
    title = part_title(n)
    toc = ''.join(f'<a href="#sec{i}">{html.escape(c["name"])}</a>\n' for i, c in enumerate(items))
    body = []
    for i, c in enumerate(items):
        lp = lesson_page(c['lesson'])
        where = (f'<a href="../lessons/{lp}">Lesson {c["lesson"]:02d}</a>' if lp else f'Lesson {c["lesson"]:02d}') + f' · <code>{html.escape(c["header"])}</code>'
        body.append(f'<h2 id="sec{i}">{html.escape(c["name"])}</h2>\n<p class="catalogue-where">{where}</p>\n'
                    f'<p>{html.escape(c["what"])}</p>\n<pre><code>{html.escape(c["code"])}</code></pre>\n')
    return (f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Part {n} catalogue — FRG</title>
<link rel="stylesheet" href="../assets/course.css"></head><body>
<div id="progress"></div>
<div id="find"><input type="search" placeholder="find on page — press / "></div>
<div class="shell">
<nav class="toc">
<h4>On this page</h4>
{toc}</nav>
<main>
<div class="top-nav"><a href="../START-HERE.html">← Map</a><span>Part {n} · Catalogue</span></div>
<div class="eyebrow">Part {n} · {html.escape(title)} · Catalogue</div>
<h1><span class="emoji">🧰</span>What your engine can do after Part {n}</h1>
<div class="box teal"><span class="box-title">Nothing to write here</span>
<p>Every component Part {n} added to the engine, with what it is for and an example of using it — a page to come back to when you
need one. The examples are real code: each one is compiled against the engine's headers whenever the course is checked, so none of
them can show a call that does not exist.</p></div>

''' + '\n'.join(body) + '''
<div class="bottom-nav">
</div>

</main>
</div>
<script src="../assets/course.js"></script>
</body></html>
''')


def compile_check(source):
    env = msvc.env()
    if env is None: return f'  {source.name}: no C++ compiler found to check the examples'
    # /Zs: syntax only, as -fsyntax-only; /W4 as -Wall -Wextra, though only errors fail the check
    r = subprocess.run([msvc.tool('cl'), '/nologo', '/std:c++20', '/EHsc', '/Zs', '/W4', *msvc.includes(tests=False), str(source)],
                       capture_output=True, text=True, errors='replace', env=env)
    errors = [l for l in r.stdout.splitlines() if ' error' in l]
    return None if r.returncode == 0 or not errors else f'  {source.name}: an example does not compile:\n    ' + '\n    '.join(errors[:5])


def main():
    check = '--check' in sys.argv
    faults, written = [], 0
    OUT.mkdir(exist_ok=True)
    for source in sorted(SOURCES.glob('part*.cpp')):
        n = int(re.match(r'part(\d+)', source.stem).group(1))
        items = components(source)
        text = page(n, items)
        target = OUT / f'part-{n}.html'
        if check:
            if (e := compile_check(source)): faults.append(e)
            # the bottom navigation is written by tools/navigation.py: compare everything else
            strip = lambda s: re.sub(r'<div class="bottom-nav">.*?</div>', '', s, flags=re.S)
            if not target.exists() or strip(target.read_text(encoding='utf-8')) != strip(text):
                faults.append(f'  {target.name}: out of date with {source.name} (run tools/make_catalogues.py)')
        else:
            if target.exists():   # keep the navigation links navigation.py wrote
                nav = re.search(r'<div class="bottom-nav">.*?</div>', target.read_text(encoding='utf-8'), re.S)
                if nav: text = re.sub(r'<div class="bottom-nav">.*?</div>', lambda _: nav.group(0), text, count=1, flags=re.S)
            target.write_text(text, encoding='utf-8', newline='\n'); written += 1   # LF, as the pages are
    if check:
        print(f"  catalogues: {len(list(SOURCES.glob('part*.cpp')))} checked, {len(faults)} faults")
        for f in faults: print(f)
        sys.exit(1 if faults else 0)
    print(f"  catalogues: {written} written")


if __name__ == '__main__':
    main()
