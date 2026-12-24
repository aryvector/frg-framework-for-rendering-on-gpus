#!/usr/bin/env python3
"""
Regenerates docs/*.html from docs/*.md.

    python tools/make_docs.py        (from the course root)

Run it after editing any docs/*.md. The pages used to be converted once and
then left behind while their Markdown moved on; three of them described a
course several dozen lessons out of date. They also had empty sidebars and
their title twice — once from the template, once from the Markdown's own
heading. Now the Markdown's first heading is dropped in favour of the title
below, and the sidebar lists every section.
"""
import html
import re
from pathlib import Path
import markdown

ROOT = Path(__file__).resolve().parent.parent
DOCS = ROOT / 'docs'

TITLES = {
    'LINUX-SETUP': 'Setting up on Linux',
    'NOTES': 'How to take notes',
    'QUESTIONS': 'My questions',
    'README': 'Everyday commands',
    'ROADMAP': 'Why the parts are ordered this way',
    'STATUS': 'What is verified, and what is not',
    'STYLE': 'House style',
    'SYLLABUS': 'Every lesson, in order',
    'TODO': 'What is left',
    'USING-SPECS': 'How the shader specs work',
    'WINDOWS-SETUP': 'Setting up on Windows',
}

def prepare(md):
    out, fenced, dropped = [], False, False
    for line in md.splitlines():
        if line.strip().startswith('```'):
            fenced = not fenced
        if not fenced and line.startswith('# '):
            if not dropped:
                dropped = True            # the page title replaces it
                continue
            line = '#' + line             # any further top-level heading becomes a section
        # Markdown starts a list only after a blank line; without one, "Checked ...:" and its "- " items ran together
        # into one paragraph
        if (not fenced and re.match(r'(- |\* |\d+\. )', line) and out and out[-1].strip()
                and not re.match(r'(\s|- |\* |\d+\. |\||#)', out[-1])):
            out.append('')
        out.append(line)
    text = '\n'.join(out)
    # links between docs point at their HTML versions
    def relink(m):
        target = m.group(2)
        if (DOCS / (target + '.html')).exists():
            return f'{m.group(1)}({target}.html{m.group(3) or ""})'
        return m.group(0)
    return re.sub(r'(\[[^\]]+\])\(([A-Za-z0-9_-]+)\.md(#[^)]*)?\)', relink, text)

def page(name, md):
    title = TITLES.get(name, name.title())
    body = markdown.markdown(prepare(md), extensions=['tables', 'fenced_code'])
    heads = []
    def tag(m):
        lvl, inner = m.group(1), m.group(3)
        hid = 'sec%d' % len(heads)
        heads.append((lvl, hid, html.unescape(re.sub(r'<[^>]+>', '', inner)).strip()))
        return '<%s id="%s">%s</%s>' % (lvl, hid, inner, lvl)
    body = re.sub(r'<(h2|h3)( id="[^"]*")?>(.*?)</\1>', tag, body, flags=re.S)
    toc = ''.join('<a href="#%s"%s>%s</a>\n' % (hid, ' class="sub"' if lvl == 'h3' else '', html.escape(t))
                  for lvl, hid, t in heads)
    return ('<!DOCTYPE html>\n<html lang="en"><head><meta charset="UTF-8">'
            '<meta name="viewport" content="width=device-width, initial-scale=1">\n'
            f'<title>{html.escape(title)} — FRG</title>\n'
            '<link rel="stylesheet" href="../assets/course.css"></head><body>\n'
            '<div id="progress"></div>\n'
            '<div id="find"><input type="search" placeholder="find on page — press / "></div>\n'
            '<div class="shell">\n<nav class="toc">\n<h4>On this page</h4>\n' + toc + '</nav>\n<main>\n'
            '<div class="top-nav"><a href="../START-HERE.html">← Map</a><span>Documentation</span></div>\n'
            '<div class="eyebrow">Docs</div>\n'
            f'<h1>{html.escape(title)}</h1>\n' + body +
            '\n</main>\n</div>\n<script src="../assets/course.js"></script>\n</body></html>\n')

if __name__ == '__main__':
    for md in sorted(DOCS.glob('*.md')):
        (DOCS / (md.stem + '.html')).write_text(page(md.stem, md.read_text()))
        print('  docs/%s.html' % md.stem)
