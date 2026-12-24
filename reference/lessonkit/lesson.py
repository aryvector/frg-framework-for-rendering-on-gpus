#!/usr/bin/env python3
"""Builds one lesson page from its source (UPDATE-PLAN.md sections 1 and 5b).

    python3 lesson.py SRC COURSE [--out FILE]

SRC is a folder in the bundle (lessons/NN/) holding:
  lesson.md      the text, in the format below
  diagrams.py    optional: functions returning svgkit figures, named by @figure
  sim/           optional: simulate.py's output (summary.json, step-K.txt, chunks.json, final.txt)

lesson.md starts with "key: value" lines (lesson, title, emoji, kind, time), a blank line, then:
  # Heading                         a section of the page (Before you start, Part 1 · The problem, ...)
  ## Step N · Title {kind} `sig`    a step; kind is background, quick or think; the signature is optional
  @write                            "What you write": the markdown list that follows, to the next @ or # line
  @why                              "Why it is written that way": lines "decision | reason", to the next @ or # line
  @figure NAME                      diagrams.NAME(), an svgkit figure
  @seen [note]                      What you see now, for this step, from sim/ (count, and the lines new at this step)
  @mine [note]                      Compare with mine: this step's code from sim/chunks.json, exactly as compiled
  @outcome                          the lesson's last line from sim/final.txt ("Lesson NN · Title" and "N of N passing")
  @tests                            the test table: lines "test name | what it proves"; the step column is computed
  @fixit ID                         a fixit, from the bundle's fixits/ID/page.md and broken.txt
  @labels                           the paragraph that explains the step labels
  @box TITLE / @details SUMMARY ... @end    a box, or a collapsed part
  @practice ... @hint ... @answer ... @end  "Your turn": a task, then a hint and an answer, each opened by press-and-hold
  @question ANSWER TOL ... @hint ... @worked ... @end   a question answered with a number, checked on the page
                                    within TOL; then a hint and the worked answer, each opened by press-and-hold
  @p                                back to ordinary text after @write or @why
  @linux [TITLE] / @windows [TITLE] ... @end    a passage for one system's readers: with a title a box, else plain
An engine or testing build step (third edition, 11 November) is, in this order:
  @job                              "The job": what the code must do, its inputs, result and failures, in words
  @idea                             "The idea": the thinking that makes it work, as numbered stations (a @figure after it
                                    where there is logic)
  @plan                             "What to write" (FRG, 12 November): the job in order, in words: which function to
                                    call with what, what to do with its result, which error to return. No code lines.
  @rules                            "The rules": lines "rule | why", what the code must obey and the reason for each
                                    (a line "== label" starts a group: a long step's rules in small groups)
  @checks [note]                    "What the tests check": the names of the tests that start passing at this step,
                                    from sim/ (a name says what it checks; the @tests table's notes say how, so not here)
  @hint ... @pseudo ... @mine       behind press-and-hold, one after another: a hint, the pseudocode, my code
  @seen [note]                      What you see now
@write and @why are the earlier shape (shader and app lessons until they are converted).
The fourth shape (27 November; maintainer/RULES.md has its rules) is chosen by a header line "shape: 4". Idea steps and build
steps alternate, so a page step's number is no longer the simulation's: a build step names its own, "{quick sim=5}".
A build step is ordinary Markdown (the intro, a trace: a code block with the state after each line, the contract, a
table of further cases), then:
  @byhand                           "By hand": lines "Q: question" then "A: answer", each answer behind press-and-hold
  @nudge  (one or more)             a question that points the way, each behind its own press-and-hold, then
  @mine                             my code, behind the last one
  @seen [note]                      What you see now
A think step needs @byhand and @nudge; a quick one may leave them out. @job, @idea, @plan, @rules, @checks, @hint and
@pseudo are refused: the fourth shape never says a thing twice and never dictates the code.
In the fourth shape a testing lesson and an app lesson get their own @labels paragraph (LABELS_TESTING_V4, LABELS_APP_V4);
a page step's "{quick sim=K}" is read for its rail count, @seen, @mine, the test table's "Written in" and the picture's
caption, which names the page step. An app step's @seen also lists the expected.spec checks that start passing at it:
"What RunApps checks", which @checks gave before, is part of What you see now there.
Inline: {{word|key|form,form|one-sentence definition}} teaches a term; [[word]] keeps a word from being linked to a
term it only looks like ("moves" a point is not a C++ move: tools/term_links.py lists every link to check); [text](lesson:10#step-5) links a lesson,
[text](maths:3), [text](review:1-2) and [text](fixit:11a) the other pages; each target is checked to exist.
{os|words|words} shows its first words to Windows readers, its second to Linux ones; either may be empty.
A `code span` keeps the spaces at its ends (` -> ` shows its spaces); write `` `x` `` to show a backtick.
Everything else is Markdown. The page refuses to build if a build step lacks any of its four parts, a link has no
target, or the test table and the simulation disagree.
"""
from PIL import Image as _Image
import difflib, html, json, os, re, sys, time
from pathlib import Path
import markdown

KIT = Path(__file__).resolve().parent
sys.path.insert(0, str(KIT))
import kit  # noqa: E402

ORDER = KIT.parent / 'syllabus-new.txt'   # reference/syllabus-new.txt: the reading order
BUNDLE = KIT.parent
KIND_WORD = {'background': 'basics', 'quick': 'quick', 'think': 'think'}

class Fail(Exception):
    pass

def order_rows():
    sys.path.insert(0, str(BUNDLE / 'tools'))
    from renumber import read_order, slug
    rows = read_order(ORDER)
    for r in rows: r['slug'] = slug(r['title'])
    return {r['new']: r for r in rows}

def lesson_file(course, n, rows):
    found = sorted((course / 'lessons').glob(f'{n:02d}-*.html'))
    if found: return found[0].name
    return f'{n:02d}-{rows[n]["slug"]}.html'

class _KeepSpacesBacktick(markdown.inlinepatterns.BacktickInlineProcessor):
    """A code span keeps the spaces at its ends: `"Pipeline cache saved: "` and ` -> ` mean what they show. Python-Markdown
    strips them; only the `` `x` `` form (spaces round a backtick) is still trimmed, by one space each side."""
    def handleMatch(self, m, data):
        if m.group(3):
            s = m.group(3)
            if '`' in s and s.startswith(' ') and s.endswith(' '): s = s[1:-1]
            el = markdown.inlinepatterns.etree.Element(self.tag)
            el.text = markdown.util.AtomicString(markdown.util.code_escape(s))
            return el, m.start(0), m.end(0)
        return m.group(1).replace('\\\\', self.ESCAPED_BSLASH), m.start(0), m.end(0)   # an escaped backslash run

# Python-Markdown 3.10's code-span pattern, kept here: 3.11 changed BACKTICK_RE to one without the span's groups, which
# broke handleMatch above (IndexError: no such group, 21 November), so the kit no longer depends on the installed one's.
_BACKTICK_RE = r'(?:(?<!\\)((?:\\{2})+)(?=`+)|(?<!\\)(`+)(.+?)(?<!`)\2(?!`))'

class _KeepSpaces(markdown.extensions.Extension):
    def extendMarkdown(self, md_):
        md_.inlinePatterns.register(_KeepSpacesBacktick(_BACKTICK_RE), 'backtick', 190)

def md(text, ctx):
    """Markdown with the course's inline extensions."""
    def dfn(m):
        word, key, forms, definition = m.group(1), m.group(2), m.group(3), m.group(4)
        key = re.sub(r'\s+', '-', key.strip().lower())   # an id: "mesh shader" is mesh-shader
        ctx['terms'].append(key)
        return kit.dfn(word, key, [f.strip() for f in forms.split(',') if f.strip()], definition)
    text = re.sub(r'\{\{([^|{}]+)\|([A-Za-z0-9\s-]+)\|([^|{}]*)\|([^{}]+)\}\}', dfn, text)
    def link(m):
        label, kind, target = m.group(1), m.group(2), m.group(3)
        return f'[{label}]({ctx["resolve"](kind, target)})'
    text = re.sub(r'\[([^\]]+)\]\((lesson|maths|review|fixit):([^)\s]+)\)', link, text)
    # {os|on Windows|on Linux}: words for one system each; either may be empty.
    text = re.sub(r'\{os\|([^{}|]*)\|([^{}|]*)\}', lambda m: ''.join(f'<span class="os-{k}">{t}</span>' for k, t in
                  zip(('windows', 'linux'), m.groups()) if t), text)
    # [[word]] keeps a word plain: course.js links no term inside .no-term (a word used in another sense).
    # Not inside code: `[[nodiscard]]` is C++, and a fenced block is code too.
    parts = re.split(r'(```.*?```|`[^`\n]*`)', text, flags=re.S)
    text = ''.join(p if i % 2 else re.sub(r'\[\[([^\[\]]+)\]\]', lambda m: f'<span class="no-term">{m.group(1)}</span>', p)
                   for i, p in enumerate(parts))
    out = markdown.markdown(text, extensions=['fenced_code', 'tables', 'sane_lists', _KeepSpaces()], output_format='html')
    # Markdown escapes code as it should; course pages write code blocks as <pre><code> with no language class.
    out = re.sub(r'<pre><code class="language-[a-z+]+">', '<pre><code>', out)
    # A long Vulkan name in a table cell (DEPTH_STENCIL_ATTACHMENT_OPTIMAL) cannot wrap, and pushes the table past the
    # page: let it break after an underscore. Only text between tags, only names of 20 characters or more.
    def cell(m):
        parts_ = re.split(r'(<[^>]+>)', m.group(0))
        for i in range(0, len(parts_), 2):
            parts_[i] = re.sub(r'[A-Za-z0-9_]{20,}', lambda w: re.sub(r'_(?=[A-Za-z0-9])', '_<wbr>', w.group(0)), parts_[i])
        return ''.join(parts_)
    out = re.sub(r'<t[dh][ >].*?</t[dh]>', cell, out, flags=re.S)
    # A file the page cites under renders/ is shipped in lessons/renders/NN/ (ship_renders.py): link to it. Once the
    # lesson's renders are shipped, a cited file that is not there fails the build.
    shipped = ctx['course'] / 'lessons' / 'renders' / ctx['folder']
    def rlink(m):
        rel = m.group(1)
        if (shipped / rel).exists():
            return f'<a href="renders/{ctx["folder"]}/{rel}"><code>renders/{rel}</code></a>'
        if shipped.exists():
            raise Fail(f'cites renders/{rel}, which is not in lessons/renders/{ctx["folder"]}/')
        return m.group(0)
    out = re.sub(r'<code>renders/([A-Za-z0-9_./-]+)</code>', rlink, out)
    return out

def resolver(course, rows, page_n):
    def resolve(kind, target):
        if kind == 'lesson':
            num, _, frag = target.partition('#')
            n = int(num)
            if n not in rows: raise Fail(f'link to lesson {n}: no such lesson in the order')
            name = lesson_file(course, n, rows)
            href = name if n != page_n else ''
            return href + (f'#{frag}' if frag else '')
        if kind == 'maths':
            found = sorted((course / 'math-weekends').glob(f'M{int(target)}-*.html'))
            if not found: raise Fail(f'link to maths day {target}: no page')
            return f'../math-weekends/{found[0].name}'
        if kind == 'review':
            p = course / 'reviews' / f'chapter-{target}.html'
            return f'../reviews/chapter-{target}.html'
        if kind == 'fixit':
            return f'#fixit-{target}'
        raise Fail(kind)
    return resolve

def parse_header(text):
    head, _, body = text.partition('\n\n')
    meta = {}
    for line in head.splitlines():
        k, _, v = line.partition(':')
        meta[k.strip()] = v.strip()
    return meta, body

# Validation layer 1.3.275's own layout: "Validation Error: [ ID ] Object 0: ... | MessageID = 0x... | text".
LAYER_1_3_275 = re.compile(r'MessageID =|Validation (?:Error|Warning|Performance Warning|Information): \[')
LAYER_NOTE = ('These messages are from validation layer 1.3.275, on Linux. Layer 1.4.357, the newer one the course\'s '
              'later runs use, words and lays out its messages otherwise: no `[ ID ]` or `MessageID` at '
              'the start of the text, and some checks have [[IDs]] of their own. Lesson 109, Steps 2 to 6, measures both.')


# One page at a time: the first block on a page that quotes layer 1.3.275's messages gets LAYER_NOTE (10 November).
# Lesson 109 measures both versions and says it in its own words, so it gets none.
_NOTE_STATE = {'done': False, 'ctx': None, 'skip': False}


def term_block(text_):
    """kit.terminal, and after the page's first block in layer 1.3.275's layout, the note that says so."""
    out_ = kit.terminal(text_)
    st = _NOTE_STATE
    if not st['done'] and not st['skip'] and st['ctx'] is not None and LAYER_1_3_275.search(text_):
        st['done'] = True
        out_ += md(LAYER_NOTE, st['ctx'])
    return out_


# ---- Linux (24 December 2026) ---------------------------------------------------------------------------------------
# Every recording has a Linux twin: sim.linux/ beside sim/, renders/X.linux.out beside renders/X.out, a fixit's
# broken-linux.txt. The page is built twice: first from the twins, only to collect the text of each output block, then
# from the Windows files; a block whose two texts differ is written twice, and course.js shows the reader's own.
LINUX = {'on': False, 'collect': None, 'texts': [], 'notes': [], 'seen': {}}
_kit_terminal = kit.terminal


def _both_terminals(text_):
    if LINUX['on']: LINUX['collect'].append(text_); return ''
    other = LINUX['texts'].pop(0) if LINUX['texts'] else None
    if other is None or other == text_: return _kit_terminal(text_)
    return f'<div class="os-windows">{_kit_terminal(text_)}</div><div class="os-linux">{_kit_terminal(other)}</div>'


kit.terminal = _both_terminals   # kit.seen's too


def linux_twin(p):
    """The Linux recording of p, or p itself when there is none (a file that is the same on both, a source)."""
    twin = p.parent.with_name('sim.linux') / p.name if p.parent.name == 'sim' else \
        p.with_name(f'{p.stem}-linux{p.suffix}') if p.name in ('broken.txt', 'fixed.txt') else p.with_name(f'{p.stem}.linux{p.suffix}')
    return twin if twin.exists() else p


def same_place(win, lin, a, b):
    """Lines a to b (from 1, both included) of a Windows recording, found in the Linux one. Returns (first, last, sure).
    Compared without numbers, times and slashes; sure is False when an end falls where the two do not line up."""
    plain = lambda l: re.sub(r'0x[0-9a-fA-F]+|\d+', '#', l.replace('\\', '/').replace('.exe', '')).strip()
    ops = difflib.SequenceMatcher(None, [plain(l) for l in win], [plain(l) for l in lin], False).get_opcodes()
    def at(i, last):
        """The Linux boundary for Windows' boundary i (0-based, between lines)."""
        for tag, i1, i2, j1, j2 in ops:
            if i1 < i < i2: return (j1 + i - i1, True) if tag == 'equal' or i2 - i1 == j2 - j1 else (min(j2, j1 + i - i1), False)
        # on an edge: the end of what ends there, or the start of what starts there
        edge = [(j2, True) for tag, i1, i2, j1, j2 in ops if i2 == i and i2 > i1] if last else \
               [(j1, True) for tag, i1, i2, j1, j2 in ops if i1 == i and i2 > i1]
        return edge[-1] if edge else (len(lin) if last else 0, True)
    (first, s1), (end, s2) = at(a - 1, False), at(b, True)
    if not (s1 and s2 and end - first == b - a + 1) and len(win) == len(lin): return a, b, True   # one program, as many lines: they line up
    return first + 1, end, s1 and s2 and end > first


# What Windows calls a thing the text names, and what Linux calls it: shown on the pages that name it.
WINDOWS_NAMES = [
    (r'0xC0000005|-1073741819|−1073741819|3221225477', '0xC0000005, -1073741819: an access violation', 'SIGSEGV, a segmentation fault: exit code 139 in a shell, -11 in a Python script'),
    (r'0xC0000409|-1073740791|3221226505', '0xC0000409, -1073740791: a fast fail, as after std::abort()', 'SIGABRT: 134 in a shell, -6 in a Python script'),
    (r'0xC0000374|-1073740940', '0xC0000374, -1073740940: heap corruption', 'SIGABRT too, from the C library or from GCC\'s own checks: 134, -6'),
    (r'integer division by zero|0xC0000094', 'an integer division by zero', 'SIGFPE: 136 in a shell, -8 in a Python script'),
    (r'vulkan-1\.dll', 'vulkan-1.dll, the Vulkan loader', 'libvulkan.so.1'),
    (r'vulkan_lvp\.dll', 'vulkan_lvp.dll, lavapipe', 'libvulkan_lvp.so')]


def linux_note(src, body, ctx):
    """The box a Linux reader gets at the top of a page with recordings or MSVC's words on it."""
    gcc = src / 'renders' / 'gcc.out'
    rows = [l.split('\t') for l in gcc.read_text(encoding='utf-8').splitlines()] if gcc.exists() else []
    names = [(w, l) for pat, w, l in WINDOWS_NAMES if re.search(pat, body)]
    if not LINUX['texts'] and not rows and not names and 'MSVC' not in body: return ''
    out = ('<p>The commands and outputs below are Linux\'s. The text quotes the Windows recordings, so a time, a version or a line '
           'number in it can differ from the output beside it.</p><details><summary>What recorded them</summary><p>Linux: CachyOS, GCC '
           '16.2, Mesa 26.3 (lavapipe), validation layer 1.4.370. Windows 11: MSVC 19.51, Mesa 25.2.8 (lavapipe), layer 1.4.357. The '
           'button at the bottom of the page switches between the two.'
           + (' The whole runs kept in a folder of their own are Windows\'.' if re.search(r'renders/(?:\w*(?:keep|kept)\w*/|mut_)', body) else '') + '</p></details>')
    if rows:
        out += ('<details><summary>The compiler\'s messages quoted here, in GCC\'s words</summary><table><tr><th>MSVC says</th><th>GCC says</th></tr>'
                + ''.join(f'<tr><td><code>{c_}</code> {html.escape(w)}</td><td>{"nothing, with the flags TestEngine.sh uses" if g == "nothing" else "<code>" + html.escape(g) + "</code>"}</td></tr>'
                          for c_, w, g in rows) + '</table></details>')
    if names:
        out += ('<details><summary>Windows\' names in the text, and Linux\'s</summary><table><tr><th>Windows</th><th>Linux</th></tr>'
                + ''.join(f'<tr><td>{html.escape(w)}</td><td>{html.escape(l)}</td></tr>' for w, l in names) + '</table></details>')
    return f'<div class="box teal os-linux"><span class="box-title">Reading this on Linux</span>{out}</div>'


def build_both(src, course):
    """build(), with the Linux recordings beside the Windows ones where they differ."""
    LINUX.update(on=True, collect=[], texts=[], notes=[], seen={})
    try: build(src, course)
    finally: LINUX['on'] = False
    LINUX['texts'] = list(LINUX['collect'])
    _NOTE_STATE.update(done=False)
    page = build(src, course)
    if LINUX['texts']: raise Fail(f'{len(LINUX["texts"])} more output blocks from the Linux recordings than from the Windows ones')
    return page


def _terminal_lines(src, arg):
    """@terminal FILE [FIRST-LAST] [linux FIRST-LAST | linux same]: real output kept beside the lesson (sim/step-0.txt, a
    fixit's broken.txt ...). The Linux twin's lines are found by same_place; the last part names them where that cannot, or,
    with "same", shows the Windows recording to everyone: the text reads it line by line and says where Linux differs."""
    parts_ = arg.split()
    given = None
    if len(parts_) == 4 and parts_[2] == 'linux': given = parts_[3]; parts_ = parts_[:2]
    twin = src / parts_[0] if given == 'same' else linux_twin(src / parts_[0])
    if LINUX['on'] and twin != src / parts_[0]:
        lin = twin.read_text(encoding='utf-8').splitlines()
        if len(parts_) == 1: return '\n'.join(lin)
        a_, b_ = (int(x) for x in parts_[1].split('-'))
        if given: a_, b_ = (int(x) for x in given.split('-'))
        else:
            win_ = (src / parts_[0]).read_text(encoding='utf-8').splitlines()
            wa, wb = a_, b_
            a_, b_, sure = same_place(win_, lin, a_, b_)
            if not sure or abs((b_ - a_) - (wb - wa)) > max(2, (wb - wa) // 4): LINUX['notes'].append(f'@terminal {arg}: Linux lines {a_}-{b_}')
        return '\n'.join(lin[a_ - 1:b_])
    text_ = (src / parts_[0]).read_text().splitlines()
    if len(parts_) > 1:
        a_, b_ = (int(x) for x in parts_[1].split('-'))
        if Path(parts_[0]).name.startswith('variants'):
            # A variants file holds one "== name" run after another: a range cited from one is a whole run, so a run
            # added later cannot shift another run's lines under the page's words (found 8 November, Lesson 56).
            heads = [i + 1 for i, l in enumerate(text_) if l.startswith('==')]
            nxt = next((h for h in heads if h > a_), len(text_) + 1)
            if a_ not in heads or b_ != nxt - 1:
                raise Fail(f'@terminal {arg}: a variants file is cited one whole run at a time, from its "==" line to the '
                           f'line before the next (runs start at lines {", ".join(map(str, heads))} of {len(text_)})')
        text_ = text_[a_ - 1:b_]
    return '\n'.join(text_)


def blocks(body):
    """Splits the body into ('heading'|'step'|'directive'|'text', ...) items, keeping each directive's own lines."""
    items, buf = [], []
    lines = body.splitlines()
    i = 0
    def flush():
        if any(x.strip() for x in buf): items.append(('text', '\n'.join(buf)))
        buf.clear()
    in_fence = False
    while i < len(lines):
        line = lines[i]
        if line.startswith('```'): in_fence = not in_fence
        if in_fence: buf.append(line); i += 1; continue
        m_step = re.match(r'^## Step (\d+) · (.+?)\s*\{(background|quick|think)(?: sim=(\d+))?\}\s*(?:`(.+)`)?\s*$', line)
        if m_step:
            flush(); items.append(('step', int(m_step.group(1)), m_step.group(2), m_step.group(3), m_step.group(5), m_step.group(4))); i += 1; continue
        if line.startswith('## '): raise Fail(f'a "##" line that is not a step: {line}')
        if line.startswith('# '):
            flush(); items.append(('heading', line[2:].strip())); i += 1; continue
        m = re.match(r'^@(\w+)\s*(.*)$', line)
        if m:
            flush()
            name, arg = m.group(1), m.group(2)
            own = []
            if name == 'byhand':                    # its Q: and A: lines run to the first blank line
                i += 1
                while i < len(lines) and lines[i].strip() and not re.match(r'^(@\w|# |## )', lines[i]):
                    own.append(lines[i]); i += 1
                items.append(('directive', name, arg, '\n'.join(own))); continue
            if name in ('job', 'idea', 'plan', 'hint', 'pseudo', 'nudge'):
                # The block ends at the next directive or heading; blank lines inside it are kept.
                i += 1
                while i < len(lines) and not re.match(r'^(@\w|# |## )', lines[i]):
                    own.append(lines[i]); i += 1
                items.append(('directive', name, arg, '\n'.join(own).strip('\n'))); continue
            if name in ('write', 'why', 'tests', 'rules'):
                # The block ends at the next directive or heading, or at a blank line followed by ordinary text
                # (for @why and @tests any blank line after a row; for @write, text that is not part of the list).
                i += 1
                while i < len(lines) and not re.match(r'^(@\w|# |## )', lines[i]):
                    if not lines[i].strip() and any(x.strip() for x in own):
                        nxt = next((x for x in lines[i + 1:] if x.strip()), '')
                        if name != 'write' or not re.match(r'^(\s+|\d+\.\s|- )', nxt): break
                    own.append(lines[i]); i += 1
                items.append(('directive', name, arg, '\n'.join(own))); continue
            if name in ('box', 'details', 'practice', 'question', 'linux', 'windows'):
                i += 1; depth = 1
                while i < len(lines):
                    if re.match(r'^@(box|details|practice|question|linux|windows)\b', lines[i]): depth += 1
                    if lines[i].strip() == '@end':
                        depth -= 1
                        if depth == 0: break
                    own.append(lines[i]); i += 1
                if i >= len(lines): raise Fail(f'@{name} {arg}: no @end')
                i += 1
                items.append(('directive', name, arg, '\n'.join(own))); continue
            if name == 'p':
                i += 1; continue
            if name in ('seen', 'checks'):          # a note may run on over the next lines, up to a blank line
                i += 1
                while i < len(lines) and lines[i].strip() and not re.match(r'^(@\w|# |## )', lines[i]):
                    arg += ' ' + lines[i].strip(); i += 1
                items.append(('directive', name, arg, '')); continue
            items.append(('directive', name, arg, '')); i += 1; continue
        buf.append(line); i += 1
    flush()
    return items

LABELS = ('<p>Each step is small. Steps marked <span class="chip basics">background</span> '
          'explain an idea the next step needs. <span class="chip quick">quick</span> steps are a few lines of code, and their '
          'explanation is short. <span class="chip think">think it through</span> steps are where the bugs live: they get a '
          'picture of the logic and an explanation of every decision, including what goes wrong if you change it.</p>'
          '<p>Every build step ends with <strong>What you see now</strong>: the count, and the lines of the tests that start '
          'passing at that step, as <code>TestEngine</code> prints them (your screen lists every test; the page shows only '
          'the new ones). Once nothing is missing, <code>TestEngine</code> prints only the count, so from then on the page '
          'names the new tests in a list. My version is folded away under <strong>Compare with mine</strong>. '
          'Write yours first; open mine to compare.</p>')

LABELS_V3 = ('<p>Each step is small. Steps marked <span class="chip basics">background</span> '
             'explain an idea the next step needs. <span class="chip quick">quick</span> steps are a few lines of code. '
             '<span class="chip think">think it through</span> steps are where the bugs live, and they get a picture of the logic.</p>'
             '<p>A build step tells you what to write, never the lines. <strong>The job</strong>: what the code must do. '
             '<strong>The idea</strong>: the thinking that makes it work. <strong>The rules</strong>: what it must obey, each with '
             'its reason. <strong>What the tests check</strong>: the tests that start passing when it is right. Then you write it. '
             'If you are stuck, three things wait under <strong>When you are stuck</strong>, each behind its own press-and-hold, in '
             'this order: a hint, the pseudocode, and my code. Take only as much as you need.</p>'
             '<p>Every build step ends with <strong>What you see now</strong>: the count, and the lines of the tests that start '
             'passing at that step, as <code>TestEngine</code> prints them (your screen lists every test; the page shows only '
             'the new ones). Once nothing is missing, <code>TestEngine</code> prints only the count, so from then on the page '
             'names the new tests in a list.</p>')

LABELS_V4 = ('<p>Each step is small, and holds one idea. Steps marked <span class="chip basics">background</span> explain '
             'it: what it is for, where it sits, then one example followed through with numbers. '
             '<span class="chip quick">quick</span> and <span class="chip think">think it through</span> steps ask you to '
             'write code; the second kind is where the bugs live.</p>'
             '<p>A step that asks for code never gives the lines. It gives a <em>trace</em>: code that calls your function, '
             'with a comment after each line saying what is true once that line has finished. A trace shows your function '
             'from outside, never how it works inside: that part is yours. Then come any further cases, and <strong>By '
             'hand</strong>: a few questions to answer on paper before you write. If you are stuck, <strong>When you are '
             'stuck</strong> holds questions that point the way, then my code, each behind its own press-and-hold.</p>'
             '<p>Every such step ends with <strong>What you see now</strong>: the count, and the tests that start passing at '
             'that step, as <code>TestEngine</code> prints them.</p>')

LABELS_TESTING_V3 = ('<p>Each step is small. Steps marked <span class="chip basics">background</span> '
                     'explain an idea the next step needs. <span class="chip quick">quick</span> steps are a test or two whose reasoning is '
                     'short. <span class="chip think">think it through</span> steps are where a test can go wrong without failing.</p>'
                     '<p>In this lesson you write tests, not framework code, and <code>JudgeTests</code> judges them: it runs them on the '
                     'correct code and on planted bugs, {worlds}. A build step tells you what to test, never the lines: <strong>The '
                     'job</strong>, <strong>The idea</strong>, <strong>The rules</strong>, and <strong>What the tests check</strong>, '
                     'the planted bugs your tests must catch at that step. If you are stuck, a hint, the pseudocode and my tests wait '
                     'under <strong>When you are stuck</strong>, each behind its own press-and-hold. Every build step ends with '
                     '<strong>What you see now</strong>: what the judge says about that step\'s tests, exactly as it prints it. The step '
                     'map counts, after each step, the planted bugs your tests catch: <em>bugs 2/{bugs}</em> is two of {bugs_words}.</p>')

LABELS_SHADER = ('<p>Each step is small. Steps marked <span class="chip basics">background</span> '
                 'explain an idea the next step needs. <span class="chip quick">quick</span> steps are a line or two of shader, and their '
                 'explanation is short. <span class="chip think">think it through</span> steps are where the mistakes live, and they '
                 'get the reasoning in full.</p>'
                 '<p>Every build step ends with <strong>What you see now</strong>: the picture your shader draws at that point, the '
                 'count, and what <code>shadertool</code> prints, in its order (there the count comes last), both from a real run. '
                 'Your screen shows a little more: a first line naming the picture it wrote, and under each failing check a '
                 '<em>Why this matters</em> and a <em>Hint</em>, which the page leaves out. My shader is folded away under '
                 '<strong>Compare with mine</strong>. Write yours first; open mine to compare.</p>')

# Work-it-out shader pages (Lesson 09 on: @question steps, no @seen): no "What you see now", no "Compare with mine".
# Its quick steps write nothing (they run the checks, or read a measurement: 09 to 46, 22 November); the build
# refuses a Work-it-out page whose quick step asks for code, so this stays true (quick_steps_write_nothing).
LABELS_SHADER_WORK = ('<p>Each step is small. Steps marked <span class="chip basics">'
                      'background</span> explain an idea the next step needs. <span class="chip quick">quick</span> steps ask '
                      'you to write nothing new (they run the checks, or read a measurement), and their explanation is short. '
                      '<span class="chip think">think it through</span> steps are where the mistakes live, and they get the '
                      'reasoning in full.</p>'
                      '<p>The <span class="chip think">think it through</span> steps here are questions answered with a number, then a '
                      'shader of your own. Each has a hint first and then the answer, folded away: work yours first, open mine to '
                      'compare. The picture above is the finished one, with what <code>shadertool</code> printed for it, from a real run.</p>')

def quick_steps_write_nothing(body):
    """LABELS_SHADER_WORK, once every quick step of the page is checked to ask for no code (its words say so)."""
    for step in re.split(r'\n(?=## Step )', body):
        head = step.split('\n', 1)[0]
        if head.startswith('## Step ') and '{quick}' in head and re.search(r'\n@(plan|mine|practice)\b', step):
            raise Fail(f'{head}: a quick step that asks for code, on a page whose labels say quick steps write nothing')
    return LABELS_SHADER_WORK

LABELS_APP = ('<p>Each step is small. Steps marked <span class="chip basics">background</span> '
              'explain an idea the next step needs. <span class="chip quick">quick</span> steps are a few lines of shader or C++, and '
              'their explanation is short. <span class="chip think">think it through</span> steps are where the mistakes live, and '
              'they get the reasoning in full.</p>'
              '<p>Every build step ends with <strong>What you see now</strong>: what <code>RunApps</code> says at that point, stage '
              'by stage, and the picture your app wrote once it runs, both from a real run with the course\'s reference framework in '
              'place of yours, and with my files as they then stand folded away under <strong>Compare with mine</strong>. Write '
              'yours first; open mine to compare. Your screen shows a little more: under each failing check a '
              '<em>Why this matters</em> and a <em>Hint</em>, and the timestamped lines of your app\'s own '
              'log, which the page leaves out.</p>')

# Added to LABELS_APP on a page where some step's RunApps run stops before the image checks (its rail shows the stage).
LABELS_APP_STAGE = (' In the step map, a step\'s count is the image checks that pass after it; where <code>RunApps</code> '
                    'stops before the image checks, it shows the stage reached instead: <em>stage 3/5</em> is stage 3 of 5.')

LABELS_TESTING = ('<p>Each step is small. Steps marked <span class="chip basics">background</span> '
                  'explain an idea the next step needs. <span class="chip quick">quick</span> steps are a test or two whose reasoning is '
                  'short. <span class="chip think">think it through</span> steps are where a test can go wrong without failing: they get '
                  'the reasoning in full.</p>'
                  '<p>In this lesson you write tests, not framework code, and <code>JudgeTests</code> judges them: it runs them on the '
                  'correct code and on planted bugs, {worlds}. Every build step ends with <strong>What '
                  'you see now</strong>: what the judge says about that step\'s tests, exactly as it prints it, and with my tests '
                  'folded away under <strong>Compare with mine</strong>. Write yours first; open mine to compare. The step map '
                  'counts, after each step, the planted bugs your tests catch: <em>bugs 2/{bugs}</em> is two of {bugs_words}.</p>')

# The fourth shape's labels for a testing lesson and an app lesson (LABELS_V4 is the engine lesson's): what a step gives
# and does not give, and what "What you see now" shows for that kind of lesson.
LABELS_TESTING_V4 = ('<p>Each step is small, and holds one idea. Steps marked <span class="chip basics">background</span> explain '
                     'it: what it is for, where it sits, then one example followed through with numbers. '
                     '<span class="chip quick">quick</span> and <span class="chip think">think it through</span> steps ask you to '
                     'write tests; the second kind is where a test can go wrong without failing.</p>'
                     '<p>In this lesson you write tests, not framework code, and <code>JudgeTests</code> judges them: it runs them on the '
                     'correct code and on planted bugs, {worlds}. A step that asks for tests never gives the lines. It shows the code '
                     'under test from outside: calls, with a comment after each saying what is true once it has finished, and the '
                     'mistakes your tests must catch. Then <strong>By hand</strong>: a few questions to answer on paper before you '
                     'write. If you are stuck, <strong>When you are stuck</strong> holds questions that point the way, then my tests, '
                     'each behind its own press-and-hold.</p>'
                     '<p>Every such step ends with <strong>What you see now</strong>: what the judge says about that step\'s tests, '
                     'exactly as it prints it. The step map counts, after each step, the planted bugs your tests catch: '
                     '<em>bugs 2/{bugs}</em> is two of {bugs_words}.</p>')

LABELS_APP_V4 = ('<p>Each step is small, and holds one idea. Steps marked <span class="chip basics">background</span> explain '
                 'it: what it is for, where it sits, then one example followed through with numbers. '
                 '<span class="chip quick">quick</span> and <span class="chip think">think it through</span> steps ask you to '
                 'write shader or C++ code; the second kind is where the mistakes live.</p>'
                 '<p>A step that asks for code never gives the lines. It shows what the code must do from outside: the calls, with '
                 'a comment after each saying what is true once it has finished, or the values and the picture that must come out. '
                 'Then <strong>By hand</strong>: a few questions to answer on paper before you write. If you are stuck, '
                 '<strong>When you are stuck</strong> holds questions that point the way, then my files, each behind its own '
                 'press-and-hold.</p>'
                 '<p>Every such step ends with <strong>What you see now</strong>: what <code>RunApps</code> says at that point, stage '
                 'by stage, the assignment\'s checks that start passing, and the picture your app wrote once it runs, from a real run '
                 'with the course\'s reference framework in place of yours. Your screen shows a little more: under each failing '
                 'check a <em>Why this matters</em> and a <em>Hint</em>, and the timestamped lines of your app\'s own log, which the '
                 'page leaves out.</p>')

NUMBER_WORDS = ['no', 'one', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight', 'nine', 'ten', 'eleven', 'twelve',
                'thirteen', 'fourteen', 'fifteen', 'sixteen', 'seventeen', 'eighteen', 'nineteen', 'twenty']

def testing_bugs(course, n):
    """The number of planted bugs in the lesson's judge.txt ("bug:" lines), for the labels paragraph's example: the step
    map of a lesson with eleven bugs says "bugs 2/11", so the example says so too (found 7 November: it said 2/5)."""
    found = sorted((course / 'testing').glob(f'{n:02d}-*/judge.txt'))
    if not found: raise Fail(f'no testing/{n:02d}-*/judge.txt for the labels paragraph')
    count = sum(1 for l in found[0].read_text().splitlines() if l.startswith('bug:'))
    if not 2 <= count < len(NUMBER_WORDS): raise Fail(f'{found[0]}: {count} bugs: the labels paragraph needs new words')
    return count, NUMBER_WORDS[count]

def testing_worlds(course, n):
    """Where LABELS_TESTING says the judge runs the tests, from the lesson's judge.txt "world:" lines: "on this GPU" for the
    one world "this"; with pretend devices as well, "on this GPU and on pretend smaller ones", which is said only when
    every pretend world takes something away (each of its settings starts with no- or max-), so that the words stay true."""
    found = sorted((course / 'testing').glob(f'{n:02d}-*/judge.txt'))
    if not found: raise Fail(f'no testing/{n:02d}-*/judge.txt for the labels paragraph')
    worlds = [[x.strip() for x in l[len('world:'):].split('|')] for l in found[0].read_text().splitlines() if l.startswith('world:')]
    if not worlds or worlds[0][0] != 'this': raise Fail(f'{found[0]}: the first world must be "this"')
    if len(worlds) == 1: return 'on this GPU'
    pretend = without_layer = False
    for w in worlds[1:]:
        settings = [s for s in (w[2] if len(w) > 2 else '').split(';') if s]
        if settings == ['no-layer=VK_LAYER_KHRONOS_validation']:   # the judge hides the layer (Judge.cpp): not a pretend device
            without_layer = True
            continue
        if not settings or not all(s.startswith(('no-', 'max-')) and not s.startswith('no-layer=') for s in settings):
            raise Fail(f'{found[0]}: world "{w[0]}" is not only smaller ({w[2] if len(w) > 2 else ""}): the labels paragraph needs new words')
        pretend = True
    if pretend and without_layer: return 'on this GPU, on pretend smaller ones, and on this GPU without the validation layer'
    if without_layer: return 'on this GPU, with the validation layer and without it'
    return 'on this GPU and on pretend smaller ones'

def render_fixit(ident, ctx):
    src = BUNDLE / 'fixits' / ident / 'page.md'
    if not src.exists(): raise Fail(f'fixit {ident}: no {src}')
    meta, body = parse_header(src.read_text())
    broken = BUNDLE / 'fixits' / ident / 'broken.txt'
    if LINUX['on']: broken = linux_twin(broken)
    parts = re.split(r'^@(output|hint1|hint2|answer)\s*$', body, flags=re.M)
    task, sections = parts[0], dict(zip(parts[1::2], parts[2::2]))
    if not all(k in sections for k in ('hint1', 'hint2', 'answer')): raise Fail(f'fixit {ident}: needs @hint1, @hint2 and @answer')
    folder = sorted((ctx['course'] / 'originals' / 'fixit').glob(f'{ident}-*'))
    if not folder: raise Fail(f'fixit {ident}: no folder in the course originals/fixit/')
    inner = md(task, ctx)
    if 'output' in sections:
        if not broken.exists(): raise Fail(f'fixit {ident}: the page shows its output, and there is no broken.txt (run verify_fixits.py)')
        shown = broken.read_text().rstrip('\n')
        inner += term_block(shown)
        # The run used the course's reference engine as "your" engine; say what its file name means, once, unless the
        # page already does (added 8 November: 24 fixits show Reference.cpp lines, 3 pages explained them).
        if 'Reference.cpp:' in shown and 'Reference.cpp' not in body:
            inner += ('<p>Log lines end in the file and line that wrote them. This run used the course\'s own reference '
                      'framework, <code>Reference.cpp</code>, as your FRG; on your machine they name your own files and lines.</p>')
        inner += md(sections['output'], ctx)
    # Windows first since 3 December 2026 (the learner's machine); the fixit's run above is a Windows run.
    inner += (f'<p>Run it from the course folder: <code>FixIt.bat {ident}</code>. The code is in <code>fixit/{folder[0].name}</code>.</p>')
    inner += kit.hints(md(sections['hint1'], ctx)[3:-4] if sections['hint1'].strip().count('\n\n') == 0 else md(sections['hint1'], ctx),
                       md(sections['hint2'], ctx)[3:-4] if sections['hint2'].strip().count('\n\n') == 0 else md(sections['hint2'], ctx),
                       md(sections['answer'], ctx))
    kind = meta['kind'].capitalize()
    return f'<div id="fixit-{ident}"></div>' + kit.fixit(ident, kind, meta['whose'], meta['title'], inner)

def app_lines(text):
    """RunApps' output for a page: the stages, the checks and what they found, without the why and hint paragraphs or the log."""
    keep, skipping = [], False
    for l in text.splitlines():
        if re.match(r'^\d\d:\d\d:\d\d\.\d{3} ', l): continue                  # the app's own log lines
        if l.strip() in ('Why this matters', 'Hint'): skipping = True; continue
        if skipping and not l.startswith(' ' * 13): skipping = False   # the paragraphs sit deeper than a check's findings
        if skipping: continue
        keep.append(l)
    text_ = '\n'.join(keep).strip('\n')
    return re.sub(r'\n{3,}', '\n\n', text_)


def render_figure(course, image, alt):
    """A real render, at its own size; a picture under 16 pixels high (a strip of results, 256 by 2) is drawn enlarged,
    each pixel a block, so that it can be seen at all, with a caption that says how it was enlarged."""
    iw, ih = _Image.open(course / 'lessons' / 'images' / image).size
    if ih >= 16:
        return f'<figure class="render"><img src="images/{image}" width="{iw}" height="{ih}" alt="{alt}"></figure>'
    sx = max(1, min(32, 512 // iw))                  # at most 512 wide
    sy = max(sx, -(-48 // ih))                       # at least 48 high
    w, h = iw * sx, ih * sy
    block = f'a {sx} by {sy} block' if sx == sy else f'{sx} wide and {sy} high'
    rows = ', row 0 at the top' if ih > 1 else ''
    return (f'<figure class="render"><img src="images/{image}" width="{w}" height="{h}" '
            f'style="width:{w}px;height:auto;aspect-ratio:{w}/{h}" alt="{alt}">'
            f'<figcaption>The {iw} by {ih} picture, enlarged: each pixel is drawn {block}{rows}.</figcaption></figure>')


def build(src, course):
    src, course = Path(src), Path(course)
    rows = order_rows()
    meta, body = parse_header((src / 'lesson.md').read_text())
    # A test name the @tests list marks with [[word]] keeps that word plain wherever the page lists the name.
    plain_names = {}
    if '@tests' in body:
        for line in body[body.index('@tests'):].splitlines()[1:]:
            if not line.strip(): break
            shown_ = line.partition(' | ')[0].strip()
            plain_names[re.sub(r'\[\[([^\[\]]+)\]\]', r'\1', shown_)] = re.sub(
                r'\[\[([^\[\]]+)\]\]', r'<span class="no-term">\1</span>', html.escape(shown_))
    # A test or check name is a name: no word in it is linked as a glossary term (a check's "barrier" may be a shader's
    # barrier(), not a pipeline barrier). [[word]] in the @tests list still works, and changes nothing here.
    def test_name(t): return '<span class="no-term">' + plain_names.get(t, html.escape(t)) + '</span>'
    n = int(meta['lesson'])
    r = rows[n]
    if meta['title'] != r['title']: raise Fail(f'title "{meta["title"]}" is not the syllabus title "{r["title"]}"')
    ctx = {'terms': [], 'course': course, 'resolve': resolver(course, rows, n), 'folder': src.name}
    _NOTE_STATE.update(done=False, ctx=ctx, skip=src.name in ('66', '82', '109'))

    def terminal_html(arg):
        return term_block(_terminal_lines(src, arg))

    def image_html(arg):
        # @image FILE[,FILE...] caption: pictures in lessons/images/, side by side, from real renders
        files_, _, cap = arg.partition(' ')
        imgs = ''
        for f in files_.split(','):
            if not (course / 'lessons' / 'images' / f).exists(): raise Fail(f'@image {f}: not in lessons/images/')
            iw, ih = _Image.open(course / 'lessons' / 'images' / f).size
            # the alt text is plain: [[word]] (kept from a term link) shows only in the caption's markup
            alt = re.sub(r'\[\[([^\[\]]+)\]\]', r'\1', cap).replace('`', '')
            imgs += f'<img src="images/{f}" width="{iw}" height="{ih}" alt="{html.escape(alt)}">'
        if ',' in files_:   # several: kept in one row, shrinking together on a narrow screen, so "left" and "right" stay true
            imgs = f'<div class="row">{imgs}</div>'
        return f'<figure class="render">{imgs}<figcaption>{md(cap, ctx)[3:-4]}</figcaption></figure>'
    def box_body(text):
        """A box's or a details' body: markdown, with @terminal lines in it expanded. Any other directive inside is
        refused, so one can never again reach the page as plain text (found 4 November, Lessons 19 and 20)."""
        out, buf = [], []
        for line in (text or '').splitlines():
            m_ = re.match(r'^@(\w+)\s*(.*)$', line)
            if m_ and m_.group(1) in ('terminal', 'image'):
                if any(x.strip() for x in buf): out.append(md('\n'.join(buf), ctx))
                buf = []; out.append(terminal_html(m_.group(2)) if m_.group(1) == 'terminal' else image_html(m_.group(2)))
            elif m_:
                raise Fail(f'@{m_.group(1)} inside a box or details: only @terminal and @image are expanded there')
            else:
                buf.append(line)
        if any(x.strip() for x in buf): out.append(md('\n'.join(buf), ctx))
        return ''.join(out)
    sim = src / ('sim.linux' if LINUX['on'] and (src / 'sim.linux').is_dir() else 'sim')
    summary = json.loads((sim / 'summary.json').read_text()) if (sim / 'summary.json').exists() else None
    # Engine steps whose count is another on Linux (its GPU runs a test that Windows' skips, Lesson 73): the rail and
    # @seen show each system's own.
    counts_ = [{k: f'{v["passing"]}/{v["total"]}' for k, v in json.loads((src / d / 'summary.json').read_text()).items() if k.isdigit()}
               if meta['kind'] == 'Engine' and (src / d / 'summary.json').exists() else {} for d in ('sim', 'sim.linux')]
    differ = {k: v for k, v in counts_[1].items() if counts_[0].get(k, v) != v}
    chunks = src / 'sim' / 'chunks.json'      # the code is one for both systems
    chunks = json.loads(chunks.read_text()) if chunks.exists() else {}
    diagrams = None
    if (src / 'diagrams.py').exists():
        import importlib.util
        spec = importlib.util.spec_from_file_location(f'diagrams{n}', src / 'diagrams.py')
        diagrams = importlib.util.module_from_spec(spec); spec.loader.exec_module(diagrams)
    kind = meta['kind']
    title_html = f'{n:02d}. {kind}: {r["title"]}' if kind == 'Engine' else f'{n:02d}. {r["title"]}'
    head = ('<!DOCTYPE html>\n<html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1">\n'
            f'<title>{html.escape(title_html)} — FRG</title>\n<link rel="stylesheet" href="../assets/course.css"></head><body>\n'
            '<div id="progress"></div>\n<div id="find"><input type="search" placeholder="find on page — press / "></div>\n')
    total = summary['final']['total'] if summary else None
    page = kit.Page(n, r['title'], meta['emoji'], kind, (r['part'], r['chapter'], r['session']), head, total)
    items = blocks(body)
    note_ = linux_note(src, body, ctx)
    if note_: page.raw(note_)
    section_html, current = [], None   # current: ('section', title) or ('step', ...)
    step_parts, step_seen = {}, []
    expect = 1
    prev_ok = set(summary['0']['ok']) if summary and '0' in summary else set()
    # "What the tests check": the tests new at each step of the simulation.
    # An app step: RunApps prints only the checks that fail, so the ones that pass are the spec's titles less those.
    # The shader's checks (requires/forbids) are judged at stage 3, the picture's at stage 5.
    # Two apps per app lesson (FRG): Apps/NNa and Apps/NNb, each with its own spec; a step's summary names its app.
    def spec_checks(app_spec):
        out_ = []   # (title, stage)
        if app_spec.exists():
            kind_ = None
            for l_ in app_spec.read_text().splitlines():
                w_ = l_.split()
                if not w_: continue
                if w_[0] in ('requires', 'forbids'): kind_ = 3
                elif w_[0] in ('pixel', 'mean', 'monotonic', 'symmetric', 'region'): kind_ = 5
                elif w_[0] == 'title' and kind_: out_.append((l_[6:].strip(), kind_)); kind_ = None
        return out_
    checks_of = {x_: spec_checks(course / 'Apps' / f'{n}{x_}' / 'expected.spec') for x_ in ('a', 'b')}
    app_checks = checks_of['a'] + checks_of['b']
    def ok_of(s_):
        checks_ = checks_of.get(s_.get('app_id'), app_checks)
        if not s_.get('app') or s_.get('ok') or not checks_: return s_['ok']
        failed_ = set(s_.get('failed') or [])
        # A shader check (stage 3) passed when RunApps went past stage 3, or stopped there after judging the shader
        # (its "N of M passing" line: a missing shader file is not judged, and passes nothing). A picture check
        # (stage 5) passed when stage 5 judged the picture. Either way, only those not listed as failing.
        # (13 November: "stage > 3" credited a step that stopped at stage 3 after judging none of the shader's checks
        # to the next step, Lesson 63's review; "stage >= 3" then credited a step whose shader did not exist yet,
        # Lesson 58's review.)
        stage_ = s_.get('stage', 0); judged_ = s_.get('total') is not None
        return [t_ for t_, st_ in checks_ if t_ not in failed_ and
                (stage_ > 3 or (stage_ == 3 and judged_) if st_ == 3 else stage_ >= 5 and judged_)]
    new_at, before_of = {}, {}
    if summary and '0' in summary: before_of[summary['0'].get('app_id')] = set(ok_of(summary['0']))
    for k_ in sorted(int(x) for x in (summary or {}) if x.isdigit() and x != '0'):
        s_k = summary[str(k_)]
        now_ = ok_of(s_k)
        before_ = before_of.get(s_k.get('app_id'), set())
        new_at[k_] = [x for x in now_ if x not in before_]; before_of[s_k.get('app_id')] = set(now_)
    held = {}                         # this step's @hint and @pseudo, shown with @mine behind press-and-hold
    v4 = meta.get('shape') == '4'     # the fourth shape: see the docstring
    sim_of = {}                       # page step -> the simulation's step (its own number, before the fourth shape)
    def flush_container():
        nonlocal current
        if current is None: return
        html_ = '\n'.join(section_html)
        if current[0] == 'section': page.section(current[1], html_)
        else:
            _, num, title, k, sig, count = current
            page.step(num, title, KIND_WORD[k], sig, html_, count)
        section_html.clear()
    in_build = False
    figure_uses = {}                  # figure name -> times shown so far on this page
    for it in items:
        if it[0] == 'heading':
            flush_container(); current = ('section', it[1]); in_build = it[1].startswith('Part') and ('Build' in it[1] or 'Write the tests' in it[1])
            continue
        if it[0] == 'step':
            if held: raise Fail(f'Step {current[1]}: @hint or @pseudo without the @mine that shows them')
            flush_container()
            num, title, k, sig = it[1], it[2], it[3], it[4]
            if num != expect: raise Fail(f'Step {num} follows Step {expect - 1}')
            expect += 1
            count = None
            snum = sim_of[num] = int(it[5]) if it[5] else (None if v4 else num)
            if summary and str(snum) in summary:
                s_ = summary[str(snum)]
                if s_['total'] is None or (s_.get('app') and s_.get('stage') and s_['stage'] < 5):
                    # An app step after which RunApps stops before the image checks: there is no count of image checks
                    # (a stop on failing shader checks still counts those, 120 G8), so the rail shows the stage it
                    # reaches (LABELS_APP_STAGE says so on the page).
                    count = f'stage {s_["stage"]}/5' if s_.get('app') and s_.get('stage') else None
                elif kind == 'Testing':
                    count = f'bugs {s_["passing"]}/{s_["total"]}'   # a testing step counts planted bugs caught, not tests
                else:
                    count = f'{s_["passing"]}/{s_["total"]}'
                    if str(snum) in differ: count = f'<span class="os-windows">{count}</span><span class="os-linux">{differ[str(snum)]}</span>'
            current = ['step', num, title, k, sig, count]
            current = tuple(current)
            step_parts[num] = {'kind': k, 'build': in_build, 'parts': set()}
            continue
        if current is None: raise Fail('text before the first heading')
        if it[0] == 'text':
            section_html.append(md(it[1], ctx)); continue
        _, name, arg, own = it
        if current[0] == 'step': step_parts[current[1]]['parts'].add(name)
        if name in ('job', 'idea'):
            section_html.append(f'<p class="part-of-step">{"The job" if name == "job" else "The idea"}</p>' + md(own, ctx))
        elif name == 'plan':
            # FRG (12 November): the job in order, in words; no code lines (the held parts carry those). Checked: no
            # fenced code, and every code span is a name (Buffer::Create, vkCmdDraw, VK_FORMAT_R8G8B8A8_UNORM), a call's
            # name with empty brackets, or a literal value, never an expression or a statement.
            if '```' in own: raise Fail(f'Step {current[1]}: @plan holds a code block: What to write says it in words')
            for span in re.findall(r'`([^`]+)`', own):
                if not re.fullmatch(r'[~\w:<>.]+(\(\))?|-?[0-9.]+[uUfF]?|"[^"]*"|[\w./-]+\.\w+', span.strip()):
                    raise Fail(f'Step {current[1]}: @plan has code, not words: `{span}`')
            section_html.append('<p class="part-of-step">What to write</p>' + md(own, ctx))
        elif name == 'rules':
            rows_ = []
            for line in own.strip().splitlines():
                if not line.strip(): continue
                if line.startswith('== '):   # a group label: a long step's rules in small groups (D review, 11 Nov)
                    rows_.append((None, md(line[3:].strip(), ctx)[3:-4])); continue
                a, sep, b = split_row(line)
                if not sep: raise Fail(f'@rules line without " | ": {line}')
                rows_.append((md(a, ctx)[3:-4], md(b, ctx)[3:-4]))
            section_html.append('<p class="part-of-step">The rules</p>' + kit.why(rows_).replace('class="why"', 'class="why rules"'))
        elif name == 'checks':
            num = current[1]
            if not summary or num not in new_at: raise Fail(f'@checks in step {num}: the simulation has no step {num}')
            new = new_at[num]
            if kind == 'Testing':
                bugs = [x[4:] for x in new if x.startswith('bug ')]
                body_ = (('<p>The judge plants bugs in copies of the code your tests test; your tests must fail on each. New at this step, '
                          'these bugs are caught:</p>' + kit.ul(*(f'<code>{html.escape(b_)}</code>' for b_ in bugs)))
                         if bugs else '<p>No new planted bug is caught at this step.</p>')
            elif new and app_checks:
                body_ = (f'<p>{len(new)} of the assignment\'s checks (<code>expected.spec</code>) start{"s" if len(new) == 1 else ""} '
                         f'passing when this step is right. Each name says what it checks:</p>' + kit.ul(*(test_name(x) for x in new)))
            elif new:
                # The names only: the @tests table's "what it proves" says how, which is the answer, not the question.
                body_ = (f'<p>{len(new)} test{"" if len(new) == 1 else "s"} start{"s" if len(new) == 1 else ""} passing when this '
                         f'step is right. Each name says what it checks:</p>' + kit.ul(*(test_name(x) for x in new)))
            else:
                later = next((k_ for k_ in sorted(new_at) if k_ > num and new_at[k_]), None)
                # Only what the simulation shows: the next step at which a test starts passing (which tests use this
                # step's code is the page's to say, in a note).
                what_ = 'RunApps check' if app_checks else 'test'
                body_ = (f'<p>No new {what_} passes at this step' +
                         (f'; the next ones pass at Step {later}.' if later else '.') + '</p>')
            if arg: body_ += md(arg, ctx)
            section_html.append(f'<p class="part-of-step">{"What RunApps checks" if app_checks else "What the tests check"}</p>' + body_)
        elif name in ('hint', 'pseudo'):
            if name == 'pseudo' and 'hint' not in held: raise Fail(f'Step {current[1]}: @pseudo before @hint')
            held[name] = own
        elif name == 'nudge':
            held.setdefault('nudges', []).append(own)
        elif name == 'byhand':
            # "Q: ..." then "A: ...": each answer inside .practice, so course-ui.js puts it behind press-and-hold.
            pairs = [qa.partition('\nA:') for qa in re.split(r'^Q:\s*', own, flags=re.M)[1:]]
            # An answer (or question) that starts with a number and a full stop ("2. Each wrapper...") would become a
            # numbered list and lose its number (Lesson 01's review, E1): the stop is escaped, so the number stays text.
            num_ = lambda s_: re.sub(r'^(\d+)\.(\s)', r'\1\\.\2', s_.strip())
            pairs = [(num_(q), sep, num_(a)) for q, sep, a in pairs]
            if not pairs or any(not sep or not a.strip() for _, sep, a in pairs):
                raise Fail(f'Step {current[1]}: @byhand needs "Q: ..." lines, each followed by an "A: ..." line')
            section_html.append(
                '<div class="practice by-hand"><span class="box-title">By hand</span>'
                '<p>Work each one out on paper before you write any code.</p><ol>' +
                ''.join(f'<li>{md(q.strip(), ctx)}<details><summary>The answer</summary>{md(a.strip(), ctx)}</details></li>'
                        for q, _, a in pairs) + '</ol></div>')
        elif name == 'write':
            inner = md(own, ctx)
            inner = re.sub(r'(<li>(?:(?!</li>).)*?)<ol>', r'\1<ol type="a">', inner, flags=re.S)
            section_html.append('<p class="part-of-step">What you write</p>' + inner)
        elif name == 'why':
            rows_ = []
            for line in own.strip().splitlines():
                if not line.strip(): continue
                a, sep, b = line.partition(' | ')
                if not sep: raise Fail(f'@why line without " | ": {line}')
                rows_.append((md(a, ctx)[3:-4], md(b, ctx)[3:-4]))
            section_html.append(kit.why_block(rows_))
        elif name in ('practice', 'question'):
            second = 'answer' if name == 'practice' else 'worked'
            parts_ = re.split(r'^@(hint|answer|worked)\s*$', own, flags=re.M)
            got = dict(zip(parts_[1::2], parts_[2::2]))
            if set(got) != {'hint', second}: raise Fail(f'@{name}: needs @hint and @{second}, in that order')
            hidden = (f'<details><summary>A hint, then the {"answer" if name == "practice" else "worked answer"}</summary>'
                      f'<div class="frg-hint">{box_body(got["hint"])}</div><div class="frg-full">{box_body(got[second])}</div></details>')
            if name == 'practice':
                section_html.append(f'<div class="practice your-turn"><span class="box-title">Your turn</span>'
                                    f'{box_body(parts_[0])}{hidden}</div>')
            else:
                m_q = re.match(r'^(-?[0-9.]+)\s+([0-9.]+)$', arg.strip())
                if not m_q: raise Fail(f'@question {arg}: needs "ANSWER TOL", two numbers')
                section_html.append(f'<div class="practice frg-question" data-answer="{m_q.group(1)}" data-tol="{m_q.group(2)}">'
                                    f'<div class="practice-q">{box_body(parts_[0])}</div>{hidden}</div>')
        elif name == 'figure':
            if not diagrams or not hasattr(diagrams, arg.split()[0]): raise Fail(f'@figure {arg}: no such diagram')
            fig = getattr(diagrams, arg.split()[0])()
            fig_html = fig.html() if hasattr(fig, 'html') else fig
            shown = figure_uses[arg.split()[0]] = figure_uses.get(arg.split()[0], 0) + 1
            if shown > 1:   # ids are unique on a page: the second showing's are suffixed, and so are its references
                for id_ in re.findall(r'\bid="([^"]+)"', fig_html):
                    fig_html = re.sub(r'(\bid="|#)' + re.escape(id_) + r'(?=["\)])', r'\g<1>' + f'{id_}-{shown}', fig_html)
            section_html.append(fig_html)
        elif name == 'seen':
            if not summary: raise Fail('@seen with no simulation')
            snum = sim_of[current[1]]
            if str(snum) not in summary: raise Fail(f'@seen in step {current[1]}: the simulation has no step {snum} (no code is marked for it)')
            num = snum                    # below, the step is the simulation's: its output, its code, its picture
            s = summary[str(num)]
            out_text = (sim / f'step-{num}.txt').read_text()
            if kind == 'Testing':
                # A testing step: what the judge says now about the tests written at this step, and the bugs they caught.
                new = [t for t in s['ok'] if t not in prev_ok]
                # The tests written at this step (from its code), whether or not the judge already counted them right.
                new_tests = re.findall(r'FRG_TEST\("([^"]+)"', ''.join(chunks.get(str(num), {}).values()))
                new_bugs = [t[4:] for t in new if t.startswith('bug ')]
                lines_, keep, part = [], False, ''
                for l in out_text.splitlines():
                    if l.startswith('[3/4]') or l.startswith('[4/4]'): part = l[:5]; lines_.append(l); keep = False; continue
                    if part == '[3/4]' and l and not l.startswith(' '): lines_.append(l); keep = False; continue
                    m_ = re.match(r'^  (ok|FAILED|skipped|CRASHED|waiting) +(\S.*)$', l)
                    if part == '[3/4]' and m_: keep = m_.group(2).strip() in new_tests; (lines_.append(l) if keep else None); continue
                    m_ = re.match(r'^  bug (\w+)', l)
                    if part == '[4/4]' and m_: keep = m_.group(1) in new_bugs; (lines_.append(l) if keep else None); continue
                    if keep and l.startswith('    '): lines_.append(l); continue
                    if re.match(r'^  (PASS|Not yet)', l) or (l.startswith('  ') and lines_ and lines_[-1].startswith('  PASS')): lines_.append(l)
                    keep = False
                cleaned = []
                for l in lines_:   # a world heading with none of this step's tests under it is left out
                    if cleaned and not cleaned[-1].startswith(' ') and not cleaned[-1].startswith('[') and not l.startswith(' '): cleaned.pop()
                    cleaned.append(l)
                if cleaned and not cleaned[-1].startswith(' '): cleaned.pop()
                text_ = '\n'.join(cleaned).replace('\n[4/4]', '\n\n[4/4]').replace('\n  Not yet', '\n\n  Not yet').replace('\n  PASS', '\n\n  PASS')
                text_ = re.sub(r'\n(?=[^ \[\n][^\n]*:\n)', '\n\n', text_)
                # The worlds are the unindented headings ("this GPU, as it is:") between the judge's [3/4] and [4/4].
                part3_ = out_text.split('[3/4]', 1)[-1].split('[4/4]', 1)[0].splitlines()[1:]
                worlds_ = sum(1 for l in part3_ if l.strip() and not l.startswith(' ') and l.rstrip().endswith(':'))
                where_ = 'in its one world' if worlds_ == 1 else 'in each world'
                body_html = (f'<p><strong>{s["passing"]} of {s["total"]} planted bugs caught; {s["problems"]} '
                             f'problem{"" if s["problems"] == 1 else "s"} on the correct code.</strong> What the judge says now about '
                             f'this step\'s tests, {where_}, and the bugs they catch:</p>' + term_block(text_))
                if arg: body_html += md(arg, ctx)
                section_html.append(f'<div class="outcome seen"><span class="box-title">What you see now</span>{body_html}</div>')
                prev_ok = set(s['ok'])
                continue
            if s.get('app'):
                # An app step: what RunApps says now, stage by stage, and the picture when the app ran.
                body_html = ''
                if s['image']:
                    body_html += render_figure(course, s['image'], f'What the app wrote after step {current[1]}')
                if s['done']:
                    body_html += f'<p><strong>All five stages pass; {s["passing"]} of {s["total"]} image checks.</strong></p>'
                elif s['stage'] >= 5:
                    body_html += f'<p><strong>Four stages pass; the image: {s["passing"]} of {s["total"]} checks.</strong></p>'
                else:
                    body_html += f'<p><strong>RunApps stops at stage {s["stage"]} of 5.</strong></p>'
                body_html += term_block(app_lines(out_text))
                if v4:
                    new_ = new_at.get(num, [])
                    body_html += ((f'<p>{len(new_)} of the assignment\'s checks (<code>expected.spec</code>) start'
                                   f'{"s" if len(new_) == 1 else ""} passing at this step:</p>' + kit.ul(*(test_name(x) for x in new_)))
                                  if new_ else '<p>None of the assignment\'s checks starts passing at this step.</p>')
                if arg: body_html += md(arg, ctx)
                section_html.append(f'<div class="outcome seen"><span class="box-title">What you see now</span>{body_html}</div>')
                prev_ok = set(s['ok'])
                continue
            if kind != 'Engine' and 'image' in s:
                # A shader step: the picture the check rendered, and the checks as shadertool reports them.
                new = [t for t in s['ok'] if t not in prev_ok]
                body_html = ''
                if s['image']:
                    body_html += render_figure(course, s['image'], f'What the shader draws after step {current[1]}')
                body_html += f'<p><strong>{s["passing"]} of {s["total"]} passing.</strong></p>'   # the tool's own words
                # shadertool's output in its own order (the lesson's title line, the checks, the count last), without
                # the Why and Hint paragraphs; LABELS_SHADER says what the page leaves out.
                body_html += term_block(app_lines(out_text))
                if arg: body_html += md(arg, ctx)
                section_html.append(f'<div class="outcome seen"><span class="box-title">What you see now</span>{body_html}</div>')
                prev_ok = set(s['ok'])
                continue
            if str(num) in differ: kit.terminal = _kit_terminal   # the whole box is written for each system, below
            new = [t for t in s['ok'] if t not in prev_ok]
            lines = [l for l in out_text.splitlines() if l.startswith('  ok ') and l[12:].strip() in new]
            if new and not s.get('listed', True):
                # Nothing missing: TestEngine runs the tests together and prints the heading and the count only.
                shown = [l for l in out_text.splitlines() if l.startswith('Lesson ') or re.match(r'^  \d+ of \d+ passing', l)]
                body_html = (f'<p><strong>{s["passing"]} of {s["total"]} passing.</strong> Nothing is missing any more, so '
                             'TestEngine runs the tests together and prints only the count:</p>' + term_block(shown[0] + '\n\n' + shown[-1]) +
                             '<p>New at this step:</p>' + kit.ul(*(test_name(t) for t in new)))
            elif new and s.get('only_failures'):
                # Nothing missing, some failing: TestEngine lists only the failures; the passing names come from step 0's.
                body_html = (f'<p><strong>{s["passing"]} of {s["total"]} passing.</strong> Nothing is missing any more, so '
                             'TestEngine runs the tests together and lists only those that fail. New at this step:</p>' +
                             kit.ul(*(test_name(t) for t in new)))
            elif new:
                body_html = (f'<p><strong>{s["passing"]} of {s["total"]} passing.</strong> New at this step:</p>' + term_block('\n'.join(lines)))
            else:
                # The reason is the page's to give when it has one (a change no test on this machine can see, say).
                why = '' if arg else ': the tests that use this code also need a later step'
                body_html = (f'<p><strong>{s["passing"]} of {s["total"]} passing.</strong> No new test passes at this step'
                             f'{why}.</p>')
            if arg: body_html += md(arg, ctx)
            seen_ = f'<div class="outcome seen"><span class="box-title">What you see now</span>{body_html}</div>'
            if str(num) in differ:
                kit.terminal = _both_terminals
                if LINUX['on']: LINUX['seen'][str(num)] = seen_
                else: seen_ = f'<div class="os-windows">{seen_}</div><div class="os-linux">{LINUX["seen"][str(num)]}</div>'
            section_html.append(seen_)
            prev_ok = set(s['ok'])
        elif name == 'mine':
            num = current[1]
            got = chunks.get(str(sim_of[num]))
            if not got: raise Fail(f'@mine in step {num}: no code is marked for step {sim_of[num]}')
            code_html = ''
            for f, text in got.items():
                code_html += f'<p class="code-file"><code>{html.escape(f)}</code></p>'
                code_html += kit.code(dedent_block(text))
            note = md(arg, ctx) if arg else ''
            if held.get('nudges'):
                if set(held) != {'nudges'}: raise Fail(f'Step {num}: @nudge mixed with @hint or @pseudo')
                stages = ''.join(f'<div class="frg-reveal-stage" data-hold="Hold for question {i_}">'
                                 f'<p class="part-of-step">Question {i_}</p>{box_body(q_)}</div>'
                                 for i_, q_ in enumerate(held['nudges'], 1))
                section_html.append(
                    '<div class="practice step-help"><span class="box-title">When you are stuck</span>'
                    '<p>Write it yourself first. Then, one at a time: questions that point the way, then my code.</p>'
                    '<details class="frg-staged"><summary>Questions, then my code</summary>' + stages +
                    f'<div class="frg-reveal-stage" data-hold="Hold for my code"><p class="part-of-step">Compare with mine</p>{code_html}{note}</div>'
                    '</details></div>')
                held.clear()
            elif held:
                if set(held) != {'hint', 'pseudo'}: raise Fail(f'Step {num}: @mine needs @hint and @pseudo before it')
                long_ = [l for l in dedent_block(held['pseudo']).splitlines() if len(l) > 76]
                if long_: raise Fail(f'Step {num}: a pseudocode line of {len(long_[0])} characters (the box fits 76): {long_[0][:50]}')
                pseudo_ = '<pre class="pseudo"><code>' + html.escape(dedent_block(held['pseudo'])) + '</code></pre>'
                section_html.append(
                    '<div class="practice step-help"><span class="box-title">When you are stuck</span>'
                    '<p>Write it yourself first. Then, one at a time: a hint, the pseudocode, my code.</p>'
                    '<details class="frg-staged"><summary>A hint, the pseudocode, then my code</summary>'
                    f'<div class="frg-reveal-stage" data-hold="Hold for a hint"><p class="part-of-step">A hint</p>{box_body(held["hint"])}</div>'
                    f'<div class="frg-reveal-stage" data-hold="Hold for the pseudocode"><p class="part-of-step">The pseudocode</p>{pseudo_}</div>'
                    f'<div class="frg-reveal-stage" data-hold="Hold for my code"><p class="part-of-step">Compare with mine</p>{code_html}{note}</div>'
                    '</details></div>')
                held.clear()
            else:
                section_html.append(f'<details><summary>Compare with mine</summary>{code_html}{note}</details>')
        elif name == 'outcome' and kind == 'Testing':
            fin = summary['final']
            if fin['passing'] != fin['total'] or fin['problems']: raise Fail('the finished tests do not pass the judge')
            final_ = (sim / 'final.txt').read_text().splitlines()
            head_line = next(l for l in final_ if l.startswith('Lesson '))
            pass_at = next(i for i, l in enumerate(final_) if l.startswith('  PASS'))
            section_html.append(kit.box('What you will have at the end', term_block(head_line + '\n\n' + '\n'.join(final_[pass_at:]).rstrip()) +
                                        md(own or '', ctx), 'outcome-box'))
        elif name == 'outcome' and summary.get('final', {}).get('app'):
            body_ = ''
            for key_, file_, cap_ in (('final_a', 'final_a.txt', f'App {n}a, finished'), ('final_b', 'final_b.txt', f'App {n}b, finished')) \
                    if 'final_a' in summary else (('final', 'final.txt', 'The finished picture'),):
                if key_ not in summary: continue
                fin = summary[key_]
                if not fin['done']: raise Fail(f'the finished app ({key_}) does not pass all five stages')
                body_ += render_figure(course, fin['image'], cap_) + term_block(app_lines((sim / file_).read_text()))
            section_html.append(kit.box('What you will have at the end', body_ + md(own or '', ctx), 'outcome-box'))
        elif name == 'outcome' and kind != 'Engine':
            fin = summary['final']
            if fin['passing'] != fin['total']: raise Fail('the finished shader does not pass every check')
            img = ''
            if fin.get('image'):
                img = render_figure(course, fin['image'], 'The finished picture')
            lines_ = [l for l in (sim / 'final.txt').read_text().splitlines() if l.startswith('Lesson ') or re.match(r'^  (ok|\d+ of)', l)]
            section_html.append(kit.box('What you will have at the end', img + term_block('\n'.join(lines_)) + md(own or '', ctx), 'outcome-box'))
        elif name == 'outcome':
            fin = (sim / 'final.txt').read_text()
            head_line = next(l for l in fin.splitlines() if l.startswith('Lesson '))
            count_line = next(l for l in fin.splitlines() if re.match(r'^  \d+ of \d+ passing\.', l))
            m = re.match(r'^  (\d+) of (\d+) passing', count_line)
            if m.group(1) != m.group(2): raise Fail(f'the finished lesson does not pass everything: {count_line}')
            section_html.append(kit.box('What you will have at the end', term_block(head_line + '\n\n' + count_line) + md(own or '', ctx), 'outcome-box'))
        elif name == 'tests':
            fin_ok = summary['final']['ok']
            # a test one system does not build: its row shows on the other only
            twin = src / 'sim.linux/summary.json'
            on_linux = json.loads(twin.read_text())['final']['ok'] if twin.exists() else fin_ok
            first = {}
            for k_ in sorted((int(x) for x in summary if x.isdigit())):
                for t in summary[str(k_)]['ok']: first.setdefault(t, k_)
            written = {}   # a testing lesson: the step whose code writes each test
            for k_, files_ in chunks.items():
                for t in re.findall(r'FRG_TEST\("([^"]+)"', ''.join(files_.values())): written.setdefault(t, int(k_))
            head_ = ('<th>Test</th><th>Written in</th><th>What it checks</th>' if kind == 'Testing' else
                     '<th>Test</th><th>Passes after</th><th>What it proves</th>')
            table = [f'<table class="tests"><tr>{head_}</tr>']
            seen_names = []
            for line in own.strip().splitlines():
                if not line.strip(): continue
                t, sep, what = line.partition(' | ')
                shown = t.strip()   # [[word]] in a test name keeps that word plain, as in prose
                t = re.sub(r'\[\[([^\[\]]+)\]\]', r'\1', shown)
                if LINUX['on'] and t not in fin_ok: continue
                if t not in fin_ok: raise Fail(f'@tests names "{t}", which the finished lesson does not pass')
                seen_names.append(t)
                if kind == 'Testing':
                    if t not in written: raise Fail(f'@tests names "{t}", which no step of the answer writes')
                    when = f'Step {({s_: p_ for p_, s_ in sim_of.items()}).get(written[t], written[t])}'
                else:
                    page_of = {s_: p_ for p_, s_ in sim_of.items()}   # the fourth shape numbers page steps its own way
                    when = 'before you start' if first[t] == 0 else f'Step {page_of.get(first[t], first[t])}'
                cell = re.sub(r'\[\[([^\[\]]+)\]\]', r'<span class="no-term">\1</span>', html.escape(shown))
                row = '<tr>' if t in on_linux else '<tr class="os-windows">'
                table.append(f'{row}<td>{cell}</td><td>{when}</td><td>{md(what, ctx)[3:-4]}</td></tr>')
            missing = [t for t in fin_ok if t not in seen_names and not (kind == 'Testing' and t.startswith('bug '))]
            if missing and not LINUX['on']: raise Fail(f'@tests leaves out: {missing}')
            table.append('</table>')
            section_html.append('\n'.join(table))
        elif name == 'fixit':
            section_html.append(render_fixit(arg.strip(), ctx))
        elif name == 'terminal':
            section_html.append(terminal_html(arg))
        elif name == 'image':
            section_html.append(image_html(arg))
        elif name == 'labels':
                        v3 = '\n@job' in body
                        app_labels = LABELS_APP_V4 if v4 else LABELS_APP
                        section_html.append((LABELS_V4 if v4 else LABELS_V3 if v3 else LABELS) if kind == 'Engine' else (LABELS_TESTING_V4 if v4 else LABELS_TESTING_V3 if v3 else LABELS_TESTING).format(worlds=testing_worlds(course, n), bugs=testing_bugs(course, n)[0], bugs_words=testing_bugs(course, n)[1])
                                            if kind == 'Testing' else
                                            (app_labels[:-4] + LABELS_APP_STAGE + '</p>'
                                             if any(k.isdigit() and k != '0' and v.get('app') and v.get('total') is None for k, v in summary.items())
                                             else app_labels) if summary.get('final', {}).get('app') else (quick_steps_write_nothing(body) if '\n@question' in body and '\n@seen' not in body else LABELS_SHADER))
        elif name == 'box':
            section_html.append(kit.box(html.escape(arg), box_body(own)))
        elif name in ('linux', 'windows'):   # a passage for one system: with a title a box, else plain
            inner_ = kit.box(html.escape(arg), box_body(own)) if arg else box_body(own)
            section_html.append(f'<div class="os-{name}">{inner_}</div>')
        elif name == 'details':
            section_html.append(f'<details><summary>{html.escape(arg)}</summary>{box_body(own)}</details>')
        else:
            raise Fail(f'unknown directive @{name}')
    flush_container()
    for num, info in step_parts.items():
        if v4 and info['build'] and info['kind'] != 'background':
            banned = info['parts'] & {'job', 'idea', 'plan', 'rules', 'checks', 'hint', 'pseudo', 'write', 'why'}
            if banned: raise Fail(f'Step {num}: the fourth shape has no @{", @".join(sorted(banned))}')
            lack = ({'mine', 'seen'} | ({'byhand', 'nudge'} if info['kind'] == 'think' else set())) - info['parts']
            if lack: raise Fail(f'Step {num} is a build step without: {", ".join(sorted(lack))}')
        elif info['build'] and info['kind'] != 'background':
            new_shape = 'job' in info['parts'] or info.get('engine_kind')
            need = {'job', 'idea', 'plan', 'rules', 'checks', 'hint', 'pseudo', 'mine', 'seen'} if new_shape else {'write', 'why', 'seen', 'mine'}
            lack = need - info['parts']
            if new_shape and info['parts'] & {'write', 'why'}: raise Fail(f'Step {num} mixes @write/@why with the new shape')
            if lack: raise Fail(f'Step {num} is a build step without: {", ".join(sorted(lack))}')
    if '@box At work' not in body:
        raise Fail('no "@box At work" (UPDATE-PLAN section 1, item 6: the last step says where this meets the job)')
    footer = '<div class="bottom-nav"></div>'
    return page.render(footer), n, lesson_file(course, n, rows)

def split_row(line):
    """A table row "left | right": split at the first " | " outside a `code span`, so a rule may quote `a | b`."""
    inside = False
    for i, ch in enumerate(line):
        if ch == '`': inside = not inside
        elif not inside and line.startswith(' | ', i): return line[:i], ' | ', line[i + 3:]
    return line, '', ''

def dedent_block(text):
    lines = text.strip('\n').splitlines()
    pad = min((len(l) - len(l.lstrip()) for l in lines if l.strip()), default=0)
    return '\n'.join(l[pad:] for l in lines)
def write_page(out, page):
    """out written whole or not at all: other agents' checks read every page, never a half-written one. Windows refuses
    the replace while one of them has out open, so it is retried for up to 10 s; the .tmp never stays (TR2 E2)."""
    tmp = out.with_name(f'{out.name}.{os.getpid()}.tmp')
    try:
        tmp.write_text(page, encoding='utf-8', newline='\n')   # the same bytes on Windows as on Linux
        for i in range(200):
            try: os.replace(tmp, out); return
            except PermissionError:
                if i == 199: raise
                time.sleep(0.05)
    finally:
        tmp.unlink(missing_ok=True)

if __name__ == '__main__':
    src, course = sys.argv[1], sys.argv[2]
    try:
        page, n, name = build_both(src, course)
    except Fail as e:
        print(f'  lesson page not built: {e}'); sys.exit(1)
    out = Path(sys.argv[sys.argv.index('--out') + 1]) if '--out' in sys.argv else Path(course) / 'lessons' / name
    write_page(out, page)
    print(f'  wrote {out}')
    for l in LINUX['notes']: print(f'  check by eye: {l}')
