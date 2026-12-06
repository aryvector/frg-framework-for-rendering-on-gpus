"""Shared by the Part 6 page generators: the diagram helpers, the checks table (from a lesson's spec), practice and
harder problems, and the page shell. A lesson's generator keeps only its own words."""
import html, re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
_src = (ROOT / 'tools/diagrams/early_lessons.py').read_text()
D = {'__file__': str(ROOT / 'tools/diagrams/early_lessons.py')}
exec(_src[:_src.index("D = {}")], D)          # Box, Svg, Arrow, Text, FILL, INK, TOO_WIDE


def checks_table(spec_path):
    rows = []
    for block in re.split(r'\n(?=pixel |requires |forbids |mean |region )', (ROOT / spec_path).read_text()):
        first = block.strip().split('\n')[0]
        t = re.search(r'^title (.+)$', block, re.M); w = re.search(r'^why (.+)$', block, re.M)
        if not t: continue
        f = first.split()
        if f[0] == 'pixel': what = f'pixel ({f[1]}, {f[2]}) is rgb({f[4]}, {f[5]}, {f[6]})'
        elif f[0] in ('requires', 'forbids'): what = f'the compiled shader {"uses" if f[0] == "requires" else "does not use"} <code>{f[1]}</code>'
        elif f[0] == 'mean': what = f"the image's mean brightness is {f[1]} to {f[2]}"
        else: what = f"pixels ({f[1]}, {f[2]}) to ({f[3]}, {f[4]}): {'mean brightness' if f[5] == 'mean' else 'spread'} {f[6]} to {f[7]}"
        rows.append(f'<tr><td style="padding:5px 8px"><strong>{html.escape(t.group(1))}</strong><br><span style="color:var(--muted);font-size:13px">{what}</span></td><td style="padding:5px 8px">{html.escape(w.group(1))}</td></tr>')
    return ('<table style="width:100%;border-collapse:collapse;font-size:15px">\n<tr style="text-align:left;border-bottom:1px solid var(--line)"><th style="padding:6px 8px">Check</th><th style="padding:6px 8px">Why it is there</th></tr>' + ''.join(rows) + '</table>')


def practice(questions):
    return ('<div class="practice"><span class="practice-label">Check yourself</span>'
            + ''.join(f'<div class="practice-q">{i}. {html.escape(q)}</div><details><summary>Show answer</summary><p>{html.escape(a)}</p></details>' for i, (q, a) in enumerate(questions, 1)) + '</div>')


def harder(problems):
    return ('<div class="practice"><span class="practice-label">Harder problems</span><p style="font-size:14px;color:var(--muted);margin:0 0 10px">These want code, a trace, or a judgement — not a definition. Write the answers in <code>NOTEBOOK/</code>. Where one says <strong>Debug</strong>, work out the cause before reading on; that reasoning is the skill, not the answer.</p>'
            + ''.join(f'<div class="practice-q">H{i}. <strong>{k}.</strong> {html.escape(q)}</div><details><summary>Show answer</summary><div class="frg-hint"><span class="frg-stage">Hint</span><p>{html.escape(h)}</p></div><div class="frg-full"><span class="frg-stage">Answer</span><p>{html.escape(a)}</p></div></details>' for i, (k, q, h, a) in enumerate(problems, 1)) + '</div>')


def write_page(number, slug, title, emoji, part, chapter, session, track, sections, subs, body, parts):
    """sections: the headings in order; subs: indices shown as h3 (and indented in the contents)."""
    toc = ''.join(f'<a href="#sec{i}"' + (' class="sub"' if i in subs else '') + f'>{html.escape(t)}</a>\n' for i, t in enumerate(sections))
    for k, v in parts.items(): body = body.replace('{{' + k + '}}', v)
    body = re.sub(r'\{\{H (\d+)\}\}', lambda m: (lambda i: f'<h{3 if i in subs else 2} id="sec{i}">{html.escape(sections[i])}</h{3 if i in subs else 2}>')(int(m.group(1))), body)
    if '{{' in body: raise SystemExit(f'  lesson {number}: a placeholder is left: ' + body[body.index('{{'):body.index('{{') + 30])
    shown = f'Engine: {title}' if track == 'Engine' else title
    page = f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>{number}. {html.escape(shown)} — FRG</title>
<link rel="stylesheet" href="../assets/course.css"></head><body>
<div id="progress"></div>
<div id="find"><input type="search" placeholder="find on page — press / "></div>
<div class="shell">
<nav class="toc">
<h4>On this page</h4>
{toc}</nav>
<main>
<div class="top-nav"><a href="../START-HERE.html">← Map</a><span>Lesson {number} · Part {part} · Chapter {chapter} · Session {session}</span></div>
<div class="eyebrow">Part {part} · Chapter {chapter} · {track}</div>
<h1><span class="emoji">{emoji}</span>{html.escape(shown)}</h1>
{body}
<div class="bottom-nav">
</div>

</main>
</div>
<script src="../assets/course.js"></script>
</body></html>
'''
    out = ROOT / 'lessons' / f'{number}-{slug}.html'
    if out.exists():
        nav = re.search(r'<div class="bottom-nav">.*?</div>', out.read_text(), re.S)
        if nav: page = re.sub(r'<div class="bottom-nav">.*?</div>', lambda _: nav.group(0), page, count=1, flags=re.S)
    out.write_text(page)
    print(f'  lessons/{out.name} written')


def write_maths_page(number, slug, title, emoji, part, chapter, sections, body, parts):
    """A maths day: math-weekends/M<number>-<slug>.html, its sections all h2."""
    toc = ''.join(f'<a href="#sec{i}">{html.escape(t)}</a>\n' for i, t in enumerate(sections))
    for k, v in parts.items(): body = body.replace('{{' + k + '}}', v)
    body = re.sub(r'\{\{H (\d+)\}\}', lambda m: f'<h2 id="sec{m.group(1)}">{html.escape(sections[int(m.group(1))])}</h2>', body)
    if '{{' in body: raise SystemExit(f'  M{number}: a placeholder is left')
    page = f'''<!DOCTYPE html>
<html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>M{number}. {html.escape(title)} — FRG</title>
<link rel="stylesheet" href="../assets/course.css"></head><body>
<div id="progress"></div>
<div id="find"><input type="search" placeholder="find on page — press / "></div>
<div class="shell">
<nav class="toc">
<h4>On this page</h4>
{toc}</nav>
<main>
<div class="top-nav"><a href="../START-HERE.html">← Map</a><span>M{number} · Part {part} · Chapter {chapter} · Maths day</span></div>
<div class="eyebrow">Part {part} · Chapter {chapter} · Maths day</div>
<h1><span class="emoji">{emoji}</span>{html.escape(title)}</h1>
{body}
<div class="bottom-nav">
</div>

</main>
</div>
<script src="../assets/course.js"></script>
</body></html>
'''
    out = ROOT / 'math-weekends' / f'M{number}-{slug}.html'
    if out.exists():
        nav = re.search(r'<div class="bottom-nav">.*?</div>', out.read_text(), re.S)
        if nav: page = re.sub(r'<div class="bottom-nav">.*?</div>', lambda _: nav.group(0), page, count=1, flags=re.S)
    out.write_text(page)
    print(f'  math-weekends/{out.name} written')
