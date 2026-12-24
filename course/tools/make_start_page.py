#!/usr/bin/env python3
"""
Regenerates START-HERE.html from docs/SYLLABUS.md and the files on disk.

    python tools/make_start_page.py        (from the course root)

Run it after writing a lesson. The page used to be edited by hand, one link
at a time, and that is how every lesson from 21 to 72 ended up under Part 2's
heading. Nothing on it is typed twice now: structure comes from the syllabus,
titles from the lesson pages themselves, and every number is counted.
"""
import html
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# ---------------------------------------------------------------- the syllabus
def read_syllabus():
    text = (ROOT / 'docs' / 'SYLLABUS.md').read_text()
    parts = []
    for m in re.finditer(r'^## Part (\d) · (.+?)$(.*?)(?=^## |\Z)', text, re.M | re.S):
        num, title, body = int(m.group(1)), m.group(2).strip(), m.group(3)
        able = re.search(r'\*\*You end able to:\*\*\s*(.+?)(?:\n\n|\Z)', body, re.S)
        chapters = []
        for w in re.finditer(r'^### Chapter (\d) — (.+?)$(.*?)(?=^### |^\*\*Maths|\Z)', body, re.M | re.S):
            rows = re.findall(r'^\| (\d+) \| (.+?) \| ([SEIT]) \|', w.group(3), re.M)
            chapters.append({'num': int(w.group(1)), 'title': w.group(2).strip(),
                          'lessons': [(int(n), t.strip(), k) for n, t, k in rows]})
        maths = re.search(r'\*\*Maths days:\*\*\s*(.+)', body)
        parts.append({'num': num, 'title': title,
                      'able': ' '.join(able.group(1).split()) if able else '',
                      'chapters': chapters,
                      'maths': [x.strip() for x in maths.group(1).split('·')] if maths else []})
    return parts

# ------------------------------------------------------------- the files on disk
def page_title(path):
    s = path.read_text()
    m = re.search(r'<h1>(.*?)</h1>', s, re.S)
    if not m: return None, ''
    inner = m.group(1)
    emoji = re.search(r'<span class="emoji">(.*?)</span>', inner)
    text = re.sub(r'<[^>]+>', '', re.sub(r'<span class="emoji">.*?</span>', '', inner))
    return html.unescape(text).strip(), (emoji.group(1) if emoji else '')

def written():
    lessons, maths = {}, {}
    for f in (ROOT / 'lessons').glob('[0-9][0-9]*-*.html'):
        n = int(f.name.split('-')[0])
        t, e = page_title(f)
        lessons[n] = {'file': 'lessons/' + f.name, 'key': f.stem, 'title': t, 'emoji': e}
    for f in (ROOT / 'math-weekends').glob('M*-*.html'):
        n = int(f.name.split('-')[0][1:])
        t, e = page_title(f)
        maths[n] = {'file': 'math-weekends/' + f.name, 'key': f.stem, 'title': t, 'emoji': e}
    return lessons, maths

def counts():
    tests = sum(len(re.findall(r'^FRG_TEST\(', f.read_text(), re.M))
                for f in (ROOT / 'frg' / 'tests').glob('Test*.cpp'))
    suites = {re.match(r'Test(\d+)', f.name).group(1) for f in (ROOT / 'frg' / 'tests').glob('Test[0-9][0-9]*.cpp')}
    headers = len(list((ROOT / 'frg' / 'include').glob('*/*.hpp')))      # include/<Module>/X.hpp
    specs = len(list((ROOT / 'shader-specs').glob('*.spec')))
    app_dirs = [d for d in (ROOT / 'Apps').glob('[0-9]*[ab]') if d.is_dir()]   # Apps/56a, Apps/56b: two per app lesson
    apps = {int(d.name[:-1]) for d in app_dirs}
    early = sum(len(re.findall(r'^FRG_TEST\(', f.read_text(), re.M))
                for f in (ROOT / 'frg' / 'tests').glob('Test0[156]*.cpp'))
    modules = len([d for d in (ROOT / 'frg' / 'include').iterdir() if d.is_dir()])
    playbook = len(re.findall(r'<h2', (ROOT / 'reference' / 'debugging-playbook.html').read_text()))
    glossary = len(re.findall(r'<tr><td[^>]*><strong>', (ROOT / 'reference' / 'glossary.html').read_text()))
    return dict(tests=tests, suites=suites, headers=headers, specs=specs, apps=apps, app_dirs=len(app_dirs),
                early=early, playbook=playbook, glossary=glossary, modules=modules)

# -------------------------------------------------------------------- the page
TRACK = {'S': 'shader', 'E': 'engine', 'I': 'integration', 'T': 'testing'}

def row_written(n_label, item, labels):
    key = html.escape(item['key'])
    return (f'<div class="map-row"><input type="checkbox" class="lesson-check" id="ck-{key}" '
            f'data-key="{key}" aria-label="mark {html.escape(n_label)} complete">'
            f'<a class="map-lesson" href="{item["file"]}"><span class="num">{n_label}</span>'
            f'<span class="emoji">{item["emoji"]}</span>'
            f'<span class="map-title">{html.escape(item["title"])}</span>'
            f'<span class="track">{labels}</span></a></div>\n')

def row_upcoming(n_label, title, labels):
    return (f'<div class="map-row upcoming"><span class="check-space"></span>'
            f'<span class="map-lesson"><span class="num">{n_label}</span><span class="emoji"></span>'
            f'<span class="map-title">{html.escape(title)}</span>'
            f'<span class="track">{labels}</span></span></div>\n')

def practice_rows(part):
    """The practice pages practice/placement.json puts at the end of this part, as map rows."""
    import json
    manifest = ROOT / 'practice' / 'placement.json'
    return [r for r in (json.loads(manifest.read_text()) if manifest.exists() else []) if r['part'] == part and (ROOT / r['file']).exists()]

def review_rows():
    """The review pages tools/make_reviews.py placed, as map rows."""
    import json
    rows, manifest = {}, ROOT / 'reviews' / 'placement.json'
    for r in (json.loads(manifest.read_text()) if manifest.exists() else []):
        item = {'file': r['file'], 'key': r['key'], 'title': r['title'], 'emoji': '🎲' if r['kind'] == 'recall' else '🔁'}
        if r['kind'] == 'recall': rows.setdefault(('after', r['after']), []).append(item)
        else: rows[('chapter', r['part'], r['chapter'])] = item
    return rows

def build():
    reviews = review_rows()
    parts = read_syllabus()
    lessons, maths = written()
    c = counts()

    status = {}
    for p in parts:
        nums = [n for w in p['chapters'] for n, _, _ in w['lessons']]
        first_m = 4 * (p['num'] - 1) + 1
        have = sum(1 for n in nums if n in lessons) + sum(1 for k in range(first_m, first_m + 4) if k in maths)
        total = len(nums) + 4
        status[p['num']] = (have, total, len(nums), sum(1 for n in nums if n in lessons))

    complete = [p['num'] for p in parts if status[p['num']][0] == status[p['num']][1]]
    current = next((p for p in parts if 0 < status[p['num']][0] < status[p['num']][1]), None)
    n_lessons, n_maths = len(lessons), len(maths)
    n_all = sum(len([n for w in p['chapters'] for n, _, _ in w['lessons']]) for p in parts)
    sizes = [len(w['lessons']) for p in parts for w in p['chapters']]               # sessions in each chapter
    chapter_counts = sorted({len(p['chapters']) for p in parts})                     # chapters in each part
    lo, hi = min(sizes), max(sizes)
    def words(ns):                       # [4, 5] -> "four or five"
        names = ['no', 'one', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight', 'nine', 'ten']
        ns = [names[n] if n < len(names) else str(n) for n in ns]
        return ns[0] if len(ns) == 1 else ', '.join(ns[:-1]) + ' or ' + ns[-1]
    biggest = max(parts, key=lambda p: sum(len(w['lessons']) for w in p['chapters']))
    biggest_n = sum(len(w['lessons']) for w in biggest['chapters'])

    if complete:
        done_text = f"Part {complete[0]}" if len(complete) == 1 else f"Parts {complete[0]} to {complete[-1]}"
        subtitle = f"{done_text} complete"
    else:
        subtitle = "Part 1 in progress"
    if current:
        h, t, nl, wl = status[current['num']]
        subtitle += f"; Part {current['num']} in progress, {wl} of {nl} lessons written"
    subtitle += (". Some lessons teach shaders and how the GPU runs them; some build a Vulkan "
                 "library, test first; from Part 3, applications check that the library "
                 "actually draws. They lean on each other throughout.")

    out = []
    w = out.append
    w(f'<div class="hero"><div class="eyebrow">Six parts · chapters of {lo} to {hi} sessions · {n_maths} maths days · as long as it takes</div>\n')
    w('<div class="big-title">GPU Depth &#129504;</div>\n')
    w(f'<p class="subtitle">{subtitle}</p>\n')
    w('<ul class="stats">'
      f'<li><strong>{n_lessons}</strong> of {n_all} lessons</li>'
      f'<li><strong>{n_maths}</strong> maths days</li>'
      f'<li><strong>{c["tests"]}</strong> engine tests</li>'
      f'<li><strong>{c["specs"]}</strong> shader specs</li>'
      f'<li><strong>{c["app_dirs"]}</strong> apps to write, two in each of {len(c["apps"])} lessons</li>'
      f'<li><strong>{c["headers"]}</strong> engine headers</li></ul></div>\n\n')

    w('<div class="box os-linux"><span class="box-title">Read the Linux setup guide first</span>'
      '<p>One command installs everything: <a href="docs/LINUX-SETUP.html">Setting up on Linux</a>.</p></div>\n')
    w('<div class="box os-windows"><span class="box-title">Read WINDOWS-SETUP.md first</span>'
      '<p>Three installs: Visual Studio Build Tools, CMake, and the Vulkan SDK. You do not need a '
      'Developer Command Prompt; the scripts find the compiler themselves. If <code>g++</code> was '
      'not recognised, that file explains why and what to install instead.</p></div>\n\n')

    w('<div class="progress-panel">\n  <div class="progress-head">\n'
      '    <strong id="progress-text">0 of 0 complete</strong>\n'
      '    <button id="progress-reset" type="button">Reset</button>\n  </div>\n'
      '  <div class="progress-track"><div class="progress-fill" id="progress-fill"></div></div>\n'
      '  <p class="progress-note" id="progress-note">Lessons tick themselves when their tests, spec or app '
      'pass. Open the course with OpenCourse to see your results.</p>\n'
      '  <p><a href="HUB.html">Open the Hub</a> — every lesson\'s state and your code in one place. '
      'Press Ctrl+K on any page to search or jump anywhere.</p>\n</div>\n\n')

    w('<div class="box teal"><span class="box-title">Day one — in order</span>\n<ol>\n'
      '<li><strong>Check your machine.</strong> <code>cd frg</code> then <code>CheckSetup.bat</code>. '
      'It reports what is installed and what is missing, and '
      'says how to fix each. Setup guide: <a href="docs/WINDOWS-SETUP.html">Windows</a>, <a href="docs/LINUX-SETUP.html">Linux</a>.</li>\n'
      '<li><strong>Open the course properly.</strong> <code>OpenCourse.bat</code> '
      'serves it on this machine and brings you back where you left off; lessons then tick themselves '
      'when their checks pass. Open the folder in VS Code too: <strong>Ctrl+Shift+B</strong> runs the '
      'checks for the file you are editing.</li>\n'
      '<li><strong>See the shape of the work.</strong> <code>TestEngine.bat 1</code>. It builds, then '
      'lists the functions Lesson 01 expects you to write. That list is the lesson.</li>\n'
      f'<li><strong>Read the lesson.</strong> <a href="{lessons[1]["file"]}">01 · {html.escape(lessons[1]["title"])}</a>. '
      'Each step says what the code must do, the idea behind it, the rules it must obey and what the tests check; '
      'a hint, the pseudocode and my code wait behind press-and-hold for when you are stuck.</li>\n'
      '<li><strong>Write, run, repeat</strong> until Lesson 01 turns green — on its page, on this map and in the Hub.</li>\n'
      '<li><strong>Have your code reviewed.</strong> <code>Review.bat</code> reads it the way a reviewer '
      'would. Nothing it says fails your tests; where you disagree, write down why.</li>\n</ol>\n'
      '<p style="margin-bottom:0">Read <a href="docs/NOTES.html">How to take notes</a> before you start: '
      'one template for every lesson, in a paper notebook, and how to ask about a passage on the page itself. '
      'The lessons ask you to write things down, and a prediction recorded after the fact always feels like it was '
      'roughly right.</p></div>\n\n')

    w('<h2>Which command, for what</h2>\n<table>\n'
      '<tr><th>You want to</th><th>Run</th><th>Parts</th></tr>\n'
      '<tr><td>Check the machine is ready</td><td><code>frg\\CheckSetup.bat</code></td><td>once</td></tr>\n'
      '<tr><td>Work on an engine lesson</td><td><code>frg\\TestEngine.bat 11</code></td><td>1–6</td></tr>\n'
      '<tr><td>Find the line behind a crash</td><td><code>frg\\TestEngine.bat 11 sanitize</code></td><td>1–6</td></tr>\n'
      '<tr><td>See which lessons have tests</td><td><code>frg\\TestEngine.bat list</code></td><td>1–6</td></tr>\n'
      '<tr><td>Try the optional harder problems</td><td><code>frg\\TestEngine.bat bonus</code></td><td>1–6</td></tr>\n'
      '<tr><td>Check a shader you wrote</td><td><code>shadertool.bat --file x.frag --check shader-specs\\lesson09.spec</code></td><td>1–2</td></tr>\n'
      '<tr><td>Check the apps you wrote (both, or one: <code>56a</code>)</td><td><code>RunApps.bat 56</code></td><td>3–6</td></tr>\n'
      '<tr><td>Judge the tests you wrote in a testing lesson</td><td><code>JudgeTests.bat 52</code></td><td>2–4</td></tr>\n'
      '<tr><td>Do a fixit from a lesson page</td><td><code>FixIt.bat 11a</code></td><td>any</td></tr>\n'
      '<tr><td>Have your C++ reviewed</td><td><code>frg\\Review.bat</code></td><td>any</td></tr>\n'
      '<tr><td>Build the sample app</td><td><code>frg\\build.bat</code></td><td>any</td></tr>\n'
      '<tr><td>Remove build output</td><td><code>clean.bat --dry-run</code></td><td>any</td></tr>\n'
      '<tr><td>Report a Windows problem</td><td><code>VerifyWindows.bat</code></td><td>any</td></tr>\n'
      '</table>\n\n')

    last_m = max(maths) if maths else 0
    w('<h2>Where things are</h2>\n<table>\n<tr><th>Folder</th><th>What is in it</th></tr>\n'
      '<tr><td><code>lessons/</code></td><td>Every lesson page, numbered in order.</td></tr>\n'
      f'<tr><td><code>math-weekends/</code></td><td>The maths days, four per part: M1 to M{last_m}{"" if last_m == 4 * len(parts) else " so far"}.</td></tr>\n'
      '<tr><td><code>frg/</code></td><td>The engine. Headers in <code>include/</code>, one folder per module (<code>include/Core/</code>, <code>include/Devices/</code>, ...); your code in the same folders under <code>src/</code>.</td></tr>\n'
      '<tr><td><code>Apps/</code></td><td>Part 3 onward: the applications you write, two per app lesson (<code>56a</code>, <code>56b</code>), each with its assignment (<code>README.md</code>) and what it must draw (<code>expected.spec</code>).</td></tr>\n'
      '<tr><td><code>shader-specs/</code></td><td>What each shader lesson checks. An app\'s checks are in its folder in <code>Apps/</code>.</td></tr>\n'
      '<tr><td><code>reference/</code></td><td><a href="reference/debugging-playbook.html">Debugging playbook</a> and <a href="reference/glossary.html">glossary</a>.</td></tr>\n'
      '<tr><td><code>docs/</code></td><td><a href="docs/README.html">Everyday commands</a>, <a href="docs/SYLLABUS.html">the syllabus</a>, '
      '<a href="docs/ROADMAP.html">why the parts are ordered this way</a>, <a href="docs/STATUS.html">what is verified</a>.</td></tr>\n'
      '<tr><td><code>NOTEBOOK/</code></td><td>Yours. The written work goes here.</td></tr>\n'
      '<tr><td><code>tools/</code></td><td>Scripts that regenerate this page and the docs pages. You never need to run them.</td></tr>\n'
      '</table>\n\n')

    w(f'<h2>A chapter</h2>\n<p>Each part is {words(chapter_counts)} chapters; each chapter is {lo} to {hi} sessions, then its review page, and '
      'after each of a part\'s first four chapters a maths day. A session is one '
      'lesson. Take them at the pace that suits you — a part takes as long as it takes, and the chapters give the material '
      'a shape, not a deadline. Twice a part, somewhere you will not expect, a surprise recall page brings back fixits from lessons further and further back: remembering after a gap is what makes things stay.</p>\n<div class="schedule">'
      f'<div><span class="day">{lo}–{hi}</span>Sessions, one lesson each, in order</div>'
      '<div><span class="day">Review</span>A review page at the end of the chapter: its warm-up fixits again, the questions answered with a number from its shader lessons, and, from the second chapter on, one older fixit</div>'
      '<div><span class="day">Maths</span>The maths day, after each of a part\'s first four chapters: deliberately broader than graphics</div>'
      '</div>\n\n')

    w('<h2>The six parts</h2>\n')
    w('<div class="box teal"><span class="box-title">Written in order, verified as written</span>'
      '<p>Every written lesson\'s tests, specs and apps are checked against a reference before it '
      'ships; <a href="docs/STATUS.html">the status page</a> records what was measured and what was '
      'corrected. ' + ('Parts not yet written are specified lesson by lesson in ' if n_lessons < n_all else
      'Every lesson is named, in order, in ') +
      f'<a href="docs/SYLLABUS.html">the syllabus</a>, and a part runs to as many lessons as its '
      f'material needs — Part {biggest["num"]} is {biggest_n}.</p></div>\n')

    for p in parts:
        have, total, nl, wl = status[p['num']]
        if have == total:   badge = '<span class="status done">complete</span>'
        elif have > 0:      badge = f'<span class="status now">in progress · {wl} of {nl}</span>'
        else:               badge = '<span class="status later">planned</span>'
        w(f'<div class="part" id="part-{p["num"]}">\n<div class="part-head">'
          f'<h3>Part {p["num"]} · {html.escape(p["title"])}</h3>{badge}</div>\n')
        if p['able']:
            w(f'<p class="part-blurb"><strong>You end able to:</strong> {html.escape(p["able"])}</p>\n')
        planned = have == 0
        if planned:
            w(f'<details><summary>The {nl} planned lessons and {len(p["maths"])} maths days</summary>\n')
        first_m = 4 * (p['num'] - 1) + 1
        for wk in p['chapters']:
            w(f'<div class="map-chapter"><div class="map-chapter-title">Chapter {wk["num"]} — {html.escape(wk["title"])}</div>\n')
            for n, t, k in wk['lessons']:
                if n in lessons:
                    labels = []
                    if f'{n:02d}' in c['suites']: labels.append('engine')
                    if n in c['apps']: labels.append('app')
                    if not labels: labels.append('testing' if k == 'T' else 'shader')
                    w(row_written(f'{n:02d}', lessons[n], ' · '.join(labels)))
                else:
                    w(row_upcoming(f'{n:02d}', t, 'coming · ' + TRACK[k]))
                for r in reviews.get(('after', n), []):     # a surprise, after the session it follows
                    w(row_written('🎲', r, 'surprise recall'))
            if ('chapter', p['num'], wk['num']) in reviews:
                w(row_written('🔁', reviews[('chapter', p['num'], wk['num'])], 'review'))
            mk = first_m + wk['num'] - 1
            if wk['num'] <= 4:
                if mk in maths:
                    w(row_written(f'M{mk}', maths[mk], 'maths'))
                elif wk['num'] - 1 < len(p['maths']):
                    w(row_upcoming(f'M{mk}', p['maths'][wk['num'] - 1].capitalize(), 'coming · maths'))
            w('</div>\n')
        for r in practice_rows(p['num']):
            w('<div class="map-chapter"><div class="map-chapter-title">Practice</div>\n' + row_written(r['emoji'], r, 'practice') + '</div>\n')
        if (ROOT / 'catalogues' / f'part-{p["num"]}.html').exists():
            w(f'<div class="map-chapter"><div class="map-chapter-title">Catalogue</div>\n'
              f'<div class="map-row"><a class="map-lesson" href="catalogues/part-{p["num"]}.html"><span class="num">🧰</span>'
              f'<span class="map-title">What your engine can do after Part {p["num"]}</span><span class="track">reference</span></a></div>\n</div>\n')
        if planned:
            w('</details>\n')
        w('</div>\n\n')

    w('<h2>As you go</h2>\n')
    w('<div class="box"><span class="box-title">When you start writing applications</span>'
      '<p>From Lesson 01. <code>frg/app/main.cpp</code> is yours and <code>run.bat</code> builds and '
      'runs it, so every class you implement gets used the same evening.</p>'
      '<p>The first milestone worth naming is <strong>end of Part 1</strong>: <code>frginfo</code>, a '
      'device capability reporter with no window, because the engine cannot present yet. '
      '<strong>End of Part 2</strong> is the one that matters: a model viewer that renders. From Part 3 '
      'every app in <code>Apps/</code> is checked by <code>RunApps</code>: it builds your '
      'engine and your app, checks your shader, runs the app with validation on, and checks what it '
      'drew. A run with any validation error fails, even when the picture is right.</p></div>\n')
    w('<div class="box teal"><span class="box-title">The engine grows with it</span>'
      f'<p>Every part has an engine track. All {c["headers"]} of the engine\'s headers are in <code>frg/include/</code> '
      f'from the start, in {c["modules"]} module folders; each lesson says which you work on, and '
      '<code>frg/HEADERS.md</code> names the lesson whose tests first use each. Many tests make a real Vulkan device '
      'and check the library on it, not only its logic.</p></div>\n\n')

    w('<h2>Reference</h2>\n')
    w('<div class="box teal"><span class="box-title">For while you work</span>'
      f'<p><a href="reference/debugging-playbook.html">Debugging playbook</a> — {c["playbook"]} symptoms, '
      'their causes, and how to tell them apart. Most produce no error message, which is why the list exists.</p>'
      f'<p><a href="reference/glossary.html">Glossary</a> — {c["glossary"]} terms, what each actually '
      'means, and which lesson covers it.</p>'
      '<p><a href="docs/NOTES.html">How to take notes</a> — the notebook template, and highlight-and-ask. '
      '<a href="docs/QUESTIONS.html">My questions</a> — every question you asked on a page, with a link back to '
      'its passage.</p></div>\n')
    w('<div class="box"><span class="box-title">After six parts</span>'
      '<p>Each of these is a part on its own: validation and conformance engineering, closest of '
      'anything to your day job and deliberately left until there is enough surface to test; '
      'tile-based and mobile GPUs; the driver side, meaning what a shader compiler does between SPIR-V '
      'and ISA; and neural rendering. <a href="docs/ROADMAP.html">The roadmap</a> carries the '
      'reasoning behind each part.</p></div>\n\n')

    w('<h2>Running the tests</h2>\n')
    w('<div class="box"><span class="box-title">One command per lesson</span>\n'
      '<pre><code>cd frg\nREM lesson 5 only\nTestEngine.bat 5\nREM lesson 5 and everything before it\nTestEngine.bat 5 upto\n'
      'REM built with AddressSanitizer: a crash names its line\nTestEngine.bat 5 sanitize\n'
      'REM everything\nTestEngine.bat\nREM which lessons have tests\nTestEngine.bat list</code></pre>\n'
      '<p>It builds first and stops at a '
      'compile error rather than showing stale results.</p>'
      '<p>Use <code>upto</code> most days. Re-running earlier lessons is how you find out that '
      'today\'s change quietly broke chapter one. If the tests <em>crash</em> rather than fail, '
      '<code>TestEngine</code> says so and gives the <code>sanitize</code> command to run next.</p></div>\n')
    w('<div class="box purple"><span class="box-title">How the engine lessons work</span>'
      '<p>Tests arrive failing, and they are written to be read: each names one property a correct '
      'implementation must have, and prints a hint pointing at what to reconsider when it fails.</p>'
      f'<p>The tests of Lessons 01, 05 and 06 are pure logic. No GPU, no driver, no loader. That is a design '
      f'choice, and it is the reason their {c["early"]} tests run anywhere, with no device at all.</p></div>\n')
    return ''.join(out)

SCRIPT = ''   # ticks, the progress bar and its note are run by assets/course-ui.js, shared with the Hub


def wrap(body):
    # ids and a sidebar from the h2 and h3 headings, as every other page has
    heads = []
    def tag(m):
        lvl, inner = m.group(1), m.group(2)
        hid = 'sec%d' % len(heads)
        heads.append((lvl, hid, html.unescape(re.sub(r'<[^>]+>', '', inner)).strip()))
        return '<%s id="%s">%s</%s>' % (lvl, hid, inner, lvl)
    body = re.sub(r'<(h2|h3)>(.*?)</\1>', tag, body, flags=re.S)
    toc = '<h4>On this page</h4>\n' + ''.join(
        '<a href="#%s"%s>%s</a>\n' % (hid, ' class="sub"' if lvl == 'h3' else '', html.escape(t))
        for lvl, hid, t in heads)
    return ('<!DOCTYPE html>\n<html lang="en"><head><meta charset="UTF-8">'
            '<meta name="viewport" content="width=device-width, initial-scale=1">\n'
            '<title>GPU Depth — start here</title>\n'
            '<link rel="stylesheet" href="assets/course.css"></head><body>\n'
            '<div id="progress"></div>\n'
            '<div id="find"><input type="search" placeholder="find on page — press / "></div>\n'
            '<div class="shell">\n<nav class="toc">\n' + toc + '</nav>\n<main>\n\n' + body +
            SCRIPT + '\n</main>\n</div>\n<script src="assets/course.js"></script>\n</body></html>\n')

if __name__ == '__main__':
    (ROOT / 'START-HERE.html').write_text(wrap(build()))
    print('START-HERE.html regenerated')
