"""lessonkit: builds a lesson page in the course's second-edition layout (UPDATE-PLAN.md, sections 1, 2 and 5b).

A lesson's generator (bundle lessons/NN/page.py) makes a Page, adds its parts in order, and writes it. The kit owns the
markup the stylesheet and course.js expect: the step rail, each step's frame and its "Next" line, terms, fixits, the
"What you see now" box (from real TestEngine output), and the shell. Nothing here invents content: every count, output
and code block a page shows is passed in by its generator, which reads them from files the verification produced.
"""
import html, re
from pathlib import Path
from svgkit import Svg, COL  # noqa: F401  (re-exported for generators)

def esc(s): return html.escape(s, quote=False)
def attr(s): return html.escape(s, quote=True)
def code(s): return f'<pre><code>{esc(s.strip(chr(10)))}</code></pre>'
def c(s): return f'<code>{esc(s)}</code>'
def p(*xs): return ''.join(f'<p>{x}</p>' for x in xs)
def ul(*items): return '<ul>' + ''.join(f'<li>{x}</li>' for x in items) + '</ul>'
def ol(*items): return '<ol>' + ''.join(f'<li>{x}</li>' for x in items) + '</ol>'
def box(title, inner, kind=''): return f'<div class="box{(" " + kind) if kind else ""}"><span class="box-title">{title}</span>{inner}</div>'

def why(rows):
    """'Why it is written that way': one row per decision, the decision on the left, its reason on the right."""
    return ('<table class="why">' + ''.join(
        (f'<tr class="rule-group"><td colspan="2" style="padding:10px 8px 2px"><em>{b}</em></td></tr>' if a is None else
         f'<tr><td style="padding:4px 8px;white-space:nowrap;vertical-align:top"><strong>{a}</strong></td><td style="padding:4px 8px">{b}</td></tr>')
        for a, b in rows) + '</table>')

def substeps(x):
    """'Create, in this order. (a) ... (b) ...' becomes a lead-in and a lettered list."""
    bits = re.split(r'\s*\(([a-h])\)\s+', x)
    if len(bits) < 5: return x
    return bits[0] + '<ol type="a">' + ''.join(f'<li>{bits[i + 1]}</li>' for i in range(1, len(bits) - 1, 2)) + '</ol>'

def write_list(*items): return '<p class="part-of-step">What you write</p>' + ol(*(substeps(x) for x in items))
def why_block(rows): return '<p class="part-of-step">Why it is written that way</p>' + why(rows)

def dfn(word, key, forms, definition):
    """Where a term is taught. key: its id; forms: the words that mean it ('fence', 'fences'); definition: one sentence."""
    return (f'<dfn id="term-{attr(key)}" data-forms="{attr("|".join(forms))}" data-def="{attr(definition)}">{esc(word)}</dfn>')

def mine(src, note=''):
    return f'<details><summary>Compare with mine</summary>{code(src)}' + (f'<p>{note}</p>' if note else '') + '</details>'

def hints(h1, h2, answer):
    return (f'<details><summary>Hint 1: where to look</summary><p>{h1}</p></details>'
            f'<details><summary>Hint 2: what it means</summary><p>{h2}</p></details>'
            f'<details><summary>Answer</summary>{answer}</details>')

KIND_CHIP = {'Debug': 'think', 'Test': 'basics', 'Build': 'quick', 'Judge': 'basics', 'Tests': 'basics'}
def fixit(ident, kind, whose, title, body):
    return (f'<div class="fixit"><div class="fixit-head"><span class="chip {KIND_CHIP[kind]}">{kind}</span>'
            f'<strong>Fixit {ident}: {esc(title)}</strong><span class="fixit-who">{whose}</span></div>\n{body}\n</div>\n')

def terminal(lines):
    """Real TestEngine lines, with ok / waiting / FAILED coloured. lines: the text exactly as printed."""
    out = []
    for line in lines.split('\n'):
        e = esc(line)
        if line.startswith('  ok '): e = '<span class="ok">' + e + '</span>'
        elif line.startswith('  waiting '): e = '<span class="waiting">' + e + '</span>'
        elif line.startswith('  FAILED') or line.startswith('  CRASHED'): e = '<span class="failed">' + e + '</span>'
        out.append(e)
    return '<pre><code>' + '\n'.join(out) + '</code></pre>'

CHIP = {'basics': 'background', 'quick': 'quick', 'think': 'think it through'}

class Page:
    """One lesson page. Add parts in reading order; render() returns the HTML."""

    def __init__(self, number, title, emoji, eyebrow_kind, place, head_from, total_tests=None):
        # place: (part, chapter, session), exactly as the syllabus puts the lesson (check_prose.py enforces it)
        self.number, self.title, self.emoji, self.kind = number, title, emoji, eyebrow_kind
        self.place, self.total = place, total_tests
        self.head = head_from[:head_from.index('<div class="shell">')] if '<div class="shell">' in head_from else head_from
        self.body, self.rail, self.steps = [], [], []
        self.group = None

    # --- structure ------------------------------------------------------------------------------------------------
    def section(self, title, html_, rail_label=None):
        """A top-level part of the page (Warm-up, Before you start, Part 1 ...). Starts a rail group."""
        sid = 'sec-' + re.sub(r'[^a-z0-9]+', '-', re.sub(r'<[^>]+>', '', title).lower()).strip('-')
        self.body.append(f'<h2 id="{sid}">{title}</h2>\n{html_}\n')
        self.group = rail_label or re.sub(r'<[^>]+>', '', title)
        self.rail.append(('group', self.group, sid))

    def step(self, n, title, kind, sig, body, count=None):
        """A numbered step. kind: basics / quick / think. count: tests passing after it ('8/24'), or None."""
        sid = f'step-{n}'
        full = f'Step {n} · {title}'
        meta = f'<div class="bite-meta"><span class="chip {kind}">{CHIP[kind]}</span>' + (c(sig) if sig else '') + '</div>'
        self.steps.append((sid, n, title, kind, count))
        self.rail.append(('step', sid, n, title, kind, count))
        self.body.append(f'<div class="bite" id="{sid}" data-title="{attr(full)}">\n<h3><span class="num">Step {n}</span>{esc(title)}</h3>\n'
                         f'{meta}\n{body}\n@@NEXT:{sid}@@\n</div>\n')

    def raw(self, html_): self.body.append(html_)

    # --- output -----------------------------------------------------------------------------------------------------
    def _next_lines(self, main):
        for i, (sid, n, title, kind, count) in enumerate(self.steps):
            if i + 1 < len(self.steps):
                nsid, nn, ntitle = self.steps[i + 1][0], self.steps[i + 1][1], self.steps[i + 1][2]
                link = f'<a href="#{nsid}">Next: Step {nn} · {esc(ntitle)}</a>'
            else:
                link = '<span></span>'
            main = main.replace(f'@@NEXT:{sid}@@', f'<div class="step-next">{link}<button type="button" data-step="{sid}">Mark this step done</button></div>')
        return main

    def _rail(self):
        part, chapter, session = self.place
        out = [f'<nav class="rail" aria-label="Steps in this lesson">',
               f'<button type="button" class="rail-toggle" aria-expanded="false"><span>Lesson {self.number:02d}: <span class="now">Steps</span></span><span aria-hidden="true">▾</span></button>',
               '<div class="rail-body">',
               f'<p class="rail-title">Lesson {self.number:02d} · {esc(self.title)}</p>',
               f'<p class="rail-sub">Part {part} · Chapter {chapter} · Session {session}</p>']
        open_list = False
        for item in self.rail:
            if item[0] == 'group':
                if open_list: out.append('</ol>'); open_list = False
                out.append(f'<p class="rail-group"><a href="#{item[2]}" style="color:inherit;text-decoration:none">{esc(item[1])}</a></p>')
            else:
                _, sid, n, title, kind, count = item
                if not open_list: out.append('<ol>'); open_list = True
                cnt = f'<span class="count">{count}</span>' if count else ''
                out.append(f'<li data-step="{sid}"><button type="button" class="tick" aria-label="Mark step {n} done"></button>'
                           f'<a href="#{sid}"><span class="kind {kind}"></span><span class="n">{n}</span><span class="t">{esc(title)}</span>{cnt}</a></li>')
        if open_list: out.append('</ol>')
        out.append('<a class="rail-resume" href="#" style="display:none"></a>')
        out.append('<p class="rail-sub" style="margin-top:14px"><kbd>j</kbd> <kbd>k</kbd> next and previous step · <kbd>/</kbd> find</p>')
        out.append('</div></nav>')
        return '\n'.join(out)

    def render(self, footer_html):
        part, chapter, session = self.place
        top = (f'<div class="top-nav"><a href="../START-HERE.html">← Map</a><span>Lesson {self.number:02d} · Part {part} · '
               f'Chapter {chapter} · Session {session}</span></div>\n<div class="eyebrow">Part {part} · Chapter {chapter} · {self.kind}</div>\n'
               f'<h1><span class="emoji">{self.emoji}</span>{esc(self.title if self.title.startswith(self.kind + ":") else self.kind + ": " + self.title)}</h1>\n')
        main = top + '\n'.join(self.body) + '\n' + footer_html
        main = self._next_lines(main)
        return (self.head + '<div class="shell has-rail">\n' + self._rail() + '\n<main>\n' + main +
                '\n</main>\n</div>\n<script src="../assets/course.js"></script>\n</body></html>\n')

def seen(count, total, new_lines, note=''):
    """What you see now: the count line and the new ok lines, exactly as TestEngine printed them."""
    return (f'<div class="outcome seen"><span class="box-title">What you see now</span>'
            f'<p><strong>{count} of {total} passing.</strong> New in this step:</p>{terminal(new_lines)}'
            + (f'<p>{note}</p>' if note else '') + '</div>')
