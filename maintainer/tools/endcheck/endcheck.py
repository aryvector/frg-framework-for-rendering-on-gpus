#!/usr/bin/env python3
"""endcheck.py: the mechanical end checks of a batch of lessons in one runner (END3-BRIEF / END5-BRIEF items 1-10).

    python3 maintainer/tools/endcheck/endcheck.py --lessons 21-40 --out work/scratch/endNN
        [--steps snap,rebuild,site,item1,scan,pictures,docs,strays,verify,git | staged] [--status STATUS-21-40.md]
        [--ref-report OLD/windows-report.txt [--verify-reuse]]
    python3 maintainer/tools/endcheck/endcheck.py --selftest work/scratch/endcheck-selftest

It never writes into the live course (course) or the bundle (reference): it copies the course
into OUT/snap/gpud-course and does every write there. The steps, in this order (--steps picks some; each needs the
ones before it only where it says so):
  snap      copy of the course without build outputs and personal progress (EXCL, the vdk repo's .gitignore list)
            into OUT/snap/gpud-course (item 10).
  rebuild   in the snapshot: ship_renders for each lesson, lesson.py for each page A..B+1 (B+1 shows fixit Ba), then
            check_diagrams, check_prose, check_api_names, check_sigs; renders/NN compared with the live course (item 1).
  site      in the snapshot, cwd = it: terms, navigation --write, reviews, then the site index (the index reads the
            review pages), each then --check; check_pages; linkcheck; bottom-nav filled on pages A..B; then the
            snapshot against the live course: a difference means the live course is not up to date (item 5). Pages,
            renders/NN and fixit/NN of lessons after B are left out: the next batch's writers may be changing them.
            Page B+1 must still show fixit Ba (its `@fixit` lines up to B) in the snapshot and in the live course.
  item1     per lesson, two at once: traces.py (through heavy.py, report to OUT/item1/NN-traces.out, not the bundle),
            blockscan, leaks, shipscan, prescan (item 1). These read the live course.
  scan      items 2 and 3 on the snapshot: shipped renders (empty, forbidden), renders and fixits (account name, greps,
            any sh2py line: its trailer, its docstring sentence),
            bundle .out loader lines, built pages' text (fixits embedded) for Linux words. Text is read as UTF-16 (BOM), UTF-8 or
            cp1252; the account name is also searched in the raw bytes.
  pictures  item 4: every picture pages A..B show, date, size, whether the writer's report names it.
  docs      item 6: the Linux-word grep counts of docs/*.md and CHECKPOINT-STATUS.md in the snapshot.
  strays    item 8: strays in the live course (listed, never moved).
  verify    item 7: VerifyWindows.bat --references reference on a fresh copy of the snapshot (OUT/course), through
            heavy.py (about 30 min); its report against --ref-report with times, durations, addresses, folders blanked.
  git       item 10: what git would commit in the vdk repo (`git ls-files -co --exclude-standard course`, read from
            the working tree) against the snapshot, byte for byte: files that differ, are missing or are extra; and
            in it lesson pages 01..B, no trace file, no .sh under renders/01..B, no .tmp, no account name, no sh2py
            line (its trailer, its docstring sentence); under reference/ (the bundle, committed too) no .tmp and no account name (a .tmp under
            lessonkit/cache counts only when it is still there 2 s later). OK only when all holds and --status
            is given; then it prints the commit and the tag lessons-AA-BB (message: --status, item 9, written by a
            person) for the coordinator. It never commits or tags.
  staged    not in the default list: run it after `git add` (and any `restore --staged`), before `git commit`. The
            index under course/ against the snapshot, blob for blob (hash-object without -w: read-only); a later
            lesson's file may be staged as HEAD has it (the overlap rule); page B+1 as staged must show fixit Ba; every
            blob staged under course/ and reference/ gets the git step's checks (.tmp, account name; under course/ also
            any sh2py line).
Each step writes OUT/results/<step>.md; OUT/summary.md gathers them and the list of what is left for a person.
verify needs only the snapshot after site, so once site is done run it in a second process beside the rest:
    endcheck.py --lessons A-B --out OUT --steps verify [--ref-report ...]          (about 30 min)
    endcheck.py --lessons A-B --out OUT --steps item1,scan,pictures,docs,strays    (same OUT, at the same time)
then, both done, --steps git. Each process writes its own results/<step>.md, and the summary rereads every one.
Exit 0 when no mechanical check failed. --selftest plants a fault for every check it can and shows each is caught."""
import argparse, difflib, fnmatch, html, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, REPO_DIR, REPORTS_DIR, SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

os.environ['PYTHONDONTWRITEBYTECODE'] = '1'; sys.dont_write_bytecode = True   # no __pycache__ anywhere we run Python
os.environ.setdefault('FRG_BUNDLE', REF_DIR)   # make_reviews.py in the snapshot finds the reference folder here, not beside the snapshot
F = Path(TOOLS_DIR); C = Path(COURSE_DIR); B = Path(REF_DIR)
K = B / 'lessonkit'; VDK = Path(REPO_DIR); PY = sys.executable
sys.path.insert(0, str(F))
STEPS = ['snap', 'rebuild', 'site', 'item1', 'scan', 'pictures', 'docs', 'strays', 'verify', 'git', 'staged']

# build outputs and personal progress: the files the course never ships (the vdk repo's .gitignore leaves out the same)
EXCL =['.git/*', 'frg/build/*', 'Apps/*/Build/*', 'Apps/*/Output/*', 'Apps/.frg/*', 'apps/*/build/*', 'apps/.engine/*',
        'shadertool/build/*', 'tools/course/build/*', 'progress/results/*', 'NOTEBOOK/annotations/*', 'progress/manual/*',
        'progress/session.json', '*/.frg_check.png', '.frg_check.png']

def excluded(rel):
    return any(fnmatch.fnmatch(rel, p) for p in EXCL) or '__pycache__' in rel.split('/')

def files(root):
    """{relative posix path: Path} of every file under root that a snapshot keeps."""
    out = {}
    for f in root.rglob('*'):
        rel = f.relative_to(root).as_posix()
        if f.is_file() and not excluded(rel): out[rel] = f
    return out

def map_diff(fa, fb):
    """Of two {relative path: Path}: paths only in fa, only in fb, and those whose files differ in bytes."""
    differ = sorted(r for r in fa.keys() & fb.keys() if fa[r].read_bytes() != fb[r].read_bytes())
    return sorted(fa.keys() - fb.keys()), sorted(fb.keys() - fa.keys()), differ

def tree_diff(a, b, scope=lambda rel: True):
    """Files only in a, only in b, and differing in bytes, among the relative paths scope() accepts."""
    return map_diff({r: p for r, p in files(a).items() if scope(r)}, {r: p for r, p in files(b).items() if scope(r)})

def later_lesson(rel, b):
    """True for the page, renders/NN or fixit/NNx of a lesson after b: the next batch's writers may be changing it."""
    m = re.match(r'lessons/(\d+)-[^/]+\.html$|lessons/renders/(\d+)/|(?:originals/)?fixit/(\d+)\D', rel)
    return bool(m) and int(next(g for g in m.groups() if g)) > b

def git(repo, *args, stdin=None):
    """stdout of a read-only git command in repo (ls-files, ls-tree, cat-file, hash-object without -w)."""
    p = subprocess.run(['git', '-C', str(repo)] + list(args), input=stdin, capture_output=True,
                       stdin=None if stdin is not None else subprocess.DEVNULL)
    if p.returncode: raise SystemExit(f'git {args[0]} in {repo}: exit {p.returncode}: {p.stderr.decode(errors="replace")}')
    return p.stdout.decode('utf-8')

def git_view(repo, top='course'):
    """{path under top/: Path} of what `git add -A top` would commit: tracked and not-ignored untracked files,
    read from the working tree (a tracked file deleted there is left out: the commit deletes it)."""
    out = git(repo, 'ls-files', '-z', '-co', '--exclude-standard', top)
    return {r[len(top) + 1:]: Path(repo) / r for r in out.split('\0') if r and (Path(repo) / r).is_file()}

def fixit_ids(b):
    """The fixits of lessons up to b that page b+1 shows (`@fixit 40a` in the bundle's lesson.md): the rebuild step
    builds page b+1 for them, and the commit must carry that page (TR2 G3)."""
    md = B / 'lessons' / f'{b + 1:02d}' / 'lesson.md'
    text = md.read_text(encoding='utf-8') if md.exists() else ''
    return [m.group(1) for m in re.finditer(r'^@fixit\s+((\d+)[a-z]+)\s*$', text, re.M) if int(m.group(2)) <= b]

def fixit_missing(page_html, ids):
    """The fixits of ids that a page's html does not show (lesson.py writes <div id="fixit-40a">)."""
    return [i for i in ids if f'id="fixit-{i}"' not in page_html]

def run(cmd, cwd=None, env=None, timeout=None):
    p = subprocess.run([str(c) for c in cmd], cwd=cwd, env=env, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, timeout=timeout)
    return p.returncode, p.stdout.decode('utf-8', 'replace')

def last(text):
    return ([l for l in text.splitlines() if l.strip()][-1:] or [''])[0].strip()

# ---------------------------------------------------------------- checks shared by the run and the self-test

# items 2 and 3 (end5/scan.py): shipped renders and built pages. (?<![\w.])\./ is a ./ that starts a path (./run.sh),
# not the end of ../ or a sentence's full stop before //; (?<!--)headless skips shadertool's own --headless flag, and
# headless(?=_) keeps --headless_surface (Lesson 37)
P2 = re.compile(r'[/\\]home[/\\]\w|C:[/\\]tmp|work[/\\]scratch|frgtools|maintainer[/\\]tools|heavy\.py|gpud-course|linux|g\+\+|\bgcc\b|ubuntu|\bapt\b'
                r'|TestEngine\.sh|shadertool\.sh|(?<![\w.])\./', re.I)
P3 = re.compile(r'Linux|GCC|g\+\+|Clang|clang|Ubuntu|\bapt\b|\.sh\b|LLVM 20|15\.1\.0|1\.3\.275|two cores'
                r'|(?<!--)headless|headless(?=_)|(?<![\w.])\./', re.I)
FORBIDDEN = re.compile(r'\.sh$|^traces\.cpp$|^variants\.py$|^traces\.out$')
DOCS = re.compile(r'linux|\.sh\b|g\+\+|apt |ubuntu', re.I)

def page_text(path):
    t = re.sub(r'<script\b.*?</script>|<style\b.*?</style>', ' ', path.read_text(encoding='utf-8'), flags=re.S)
    return html.unescape(re.sub(r'<[^>]+>', '', t))

def bottom_nav_links(page_html):
    """The number of links in the page's bottom-nav (0 = the empty one a fresh build leaves; None = no bottom-nav)."""
    m = re.search(r'<div class="bottom-nav">(.*?)</div>', page_html, re.S)
    return None if m is None else len(re.findall(r'<a\b', m.group(1)))

# the account-name check (reissue/zip.py, end5/zip.py): \b: "CFArrayAppendValue" holds the name's letters;
# (?![\\/]) and (?!you\b): "C:\\Users\\you" in a C++ string is the placeholder; Users\<name> with no \b after the name
def user_regex(name):
    n = re.escape(name)
    return re.compile(r'\b' + n + r'\b|Users(?:\\+|/)' + n + r'|[A-Za-z]:(?:\\+|/)Users(?:\\+|/)(?![\\/])(?!you\b)', re.I)

def as_text(data):
    """A file's text: UTF-16 when it starts with a BOM, else UTF-8, else cp1252; None for a binary (a NUL byte, git's
    test), which is not text a learner reads."""
    if data[:2] in (b'\xff\xfe', b'\xfe\xff'): return data.decode('utf-16', 'replace')
    if b'\0' in data: return None
    try: return data.decode('utf-8')
    except UnicodeDecodeError: return data.decode('cp1252', 'replace')

def account_hit(data, user):
    """The first account name or user folder in a file's bytes, or None. Read as text (as_text), byte for byte (latin-1:
    a binary's strings) and as UTF-16LE at both byte offsets (a wide string with no BOM, as an .exe holds)."""
    for t in (as_text(data), data.decode('latin-1'), data.decode('utf-16-le', 'replace'), data[1:].decode('utf-16-le', 'replace')):
        m = t and user.search(t)
        if m: return m.group(0)
    return None

def commit_problems(view, last_lesson, user):
    """What the commit must not be (the old zip checks, end5/zip.py), on {path under course/: Path}: lesson pages
    01..last_lesson each once; no trace file; no .sh under renders/01..last_lesson; no .tmp; no account name or user
    folder."""
    problems = []
    nums = [int(m.group(1)) for m in (re.fullmatch(r'lessons/(\d{2,3})-[^/]+\.html', r) for r in view)
            if m and 1 <= int(m.group(1)) <= last_lesson]
    if sorted(nums) != list(range(1, last_lesson + 1)):
        missing = sorted(set(range(1, last_lesson + 1)) - set(nums))
        problems.append(f'lesson pages 01..{last_lesson:02d}: {len(nums)} found, missing {missing[:10]}, '
                        f'doubled {sorted({x for x in nums if nums.count(x) > 1})}')
    for pat, what in ((r'lessons/renders/.+/(traces\.cpp|variants\.py|traces\.out)$', 'trace file'),
                      (r'lessons/renders/(\d+)/.*\.sh$', f'.sh file under renders/01..{last_lesson:02d}')):
        hits = [r for r in sorted(view) if (m := re.match(pat, r)) and (what == 'trace file' or int(m.group(1)) <= last_lesson)]
        if hits: problems.append(f'{what}: {hits[:5]}')
    # A learner's own files: git ignores them, so only a forced add brings them here; the course's versions are in
    # originals/ (tools/course/MyCopies.ps1). NOTEBOOK/review-log.md is the learner's to write in: a commit that
    # changes it makes their next git pull stop (the pull collisions fixed on 14 December 2026).
    mine = [r for r in sorted(view) if re.match(r'fixit/|testing/\.(course|old)/|testing/[^/]+/MyTests\.cpp$', r)]
    if mine: problems.append(f"a learner's own files (fixit/, testing/*/MyTests.cpp): {mine[:5]}")
    log = view.get('NOTEBOOK/review-log.md')
    if log is not None:
        data = log if isinstance(log, bytes) else log.read_bytes()
        head = subprocess.run(['git', '-C', str(VDK), 'show', 'HEAD:course/NOTEBOOK/review-log.md'], capture_output=True).stdout
        if data != head: problems.append('NOTEBOOK/review-log.md changed: a learner writes in it, so their next pull would stop')
    return problems + file_problems(view, user, shipped=True)

# Any mention of sh2py in a shipped file: its trailer (sh2py.py's STAMP, '# sh2py: sha1 ...') and its docstring sentence
# (CONVERTED_BY, 'Converted by sh2py.py ...', wrapped over two lines or not). The bundle's .py keep both, ship_renders drops
# them; in the course they are leftovers (TR2-RECHECK NEW-S2, TR3 G2). A learner's file has no reason to name sh2py at all.
SH2PY = 'sh2py'
# a concurrent checkstage or resim run's write in progress (simulate.write_whole: <name>.<pid>.tmp, well under a second)
CACHE_TMP = re.compile(r'reference/lessonkit/cache/[^/]+\.\d+\.tmp$')

def read_retry(f):
    """f's bytes, retried as simulate.read_whole retries: a reader can get PermissionError while a concurrent run's
    os.replace is in progress (TR3 G3)."""
    for i in range(50):
        try: return f.read_bytes()
        except PermissionError:
            if i == 49: raise
            time.sleep(0.2)

def file_problems(view, user, shipped=False):
    """Of {path: Path, or bytes as staged}: a .tmp file (a write that died, TR2 E2), and an account name or user folder in
    any file: the checks of commit_problems that hold for reference/ too (TR2 G1). shipped (the course): also any line
    with sh2py's trailer (TR2-RECHECK NEW-S2). A .tmp under reference/lessonkit/cache in the working tree is looked at
    again 2 s later, and only one still there counts (NEW-S4). A view value None is a staged object git does not have."""
    tmps = [r for r in sorted(view) if r.endswith('.tmp')]
    if any(CACHE_TMP.match(r) and isinstance(view[r], Path) for r in tmps):
        time.sleep(2)
        tmps = [r for r in tmps if not (CACHE_TMP.match(r) and isinstance(view[r], Path)) or view[r].exists()]
    problems = [f'.tmp file: {r}' for r in tmps]
    for r, f in sorted(view.items()):
        if f is None: problems.append(f'staged object missing (a gitlink, a nested repo, or an object git lost): {r}'); continue
        try: data = f if isinstance(f, bytes) else read_retry(f)
        except FileNotFoundError: continue     # gone since the listing (a cache .tmp): `git add -A` will not commit it
        m = account_hit(data, user)
        if m: problems.append(f'account name or user folder in {r}: {m!r}')
        if shipped and SH2PY.encode() in data:
            problems += [f'sh2py line in {r}:{i}' for i, l in enumerate(data.split(b'\n'), 1) if SH2PY.encode() in l]
    return problems

def staged_blobs(top):
    """(path, bytes) of each file the index holds under top/ (ls-files -s, then one cat-file --batch: read-only), one at a
    time: reference/ and course/ are hundreds of MB. Unmerged entries come once per stage. An object git does not have (it
    answers `<sha> missing`: a gitlink) comes as (path, None) (TR3 S2)."""
    entries = [e.split('\t', 1) for e in git(VDK, 'ls-files', '-s', '-z', top).split('\0') if e]
    p = subprocess.Popen(['git', '-C', str(VDK), 'cat-file', '--batch'], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
    try:
        for meta, path in entries:
            p.stdin.write(meta.split()[1].encode() + b'\n'); p.stdin.flush()
            head = p.stdout.readline().split()
            if len(head) < 3: yield path, None; continue
            yield path, p.stdout.read(int(head[2]) + 1)[:-1]
    finally:
        p.stdin.close(); p.stdout.close(); p.wait()

def norm_report(text, course_dir):
    """A VerifyWindows report with its run folder, user folder, times, dates, durations and addresses blanked
    (cmpreport.py). The run folder is course_dir and the one the report's own "Folder:" line names (the baseline in
    maintainer/baseline/ names a neutral C:\\FRG\\course and C:\\Users\\you)."""
    own = re.search(r'^Folder: (.+?)\s*$', text, re.M)
    for d in {str(course_dir)} | ({own.group(1)} if own else set()):
        for form in sorted({d, d.replace('\\', '/'), d.replace('/', '\\')}, key=len, reverse=True):
            text = re.sub(re.escape(form), 'COURSE', text, flags=re.I)
    text = re.sub(r'\b[A-Za-z]:([/\\])Users\1[^/\\\s"]+(?=\1)', 'USERPROFILE', text, flags=re.I)
    text = re.sub(r'\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d', 'T', text)
    text = re.sub(r'\b\d\d:\d\d:\d\d(\.\d+)?', 'T', text)
    text = re.sub(r'\d+(\.\d+)? ?(ms|s|seconds|minutes)\b', 'D', text)
    text = re.sub(r'0x[0-9A-Fa-f]{6,}', 'H', text)
    text = re.sub(r'^Generated \d\d/\d\d/\d{4}', 'Generated DATE', text, flags=re.M)
    # the temp shader's path relative to the copy: its ../ count is the copy's folder depth, not a result
    text = re.sub(r'"rel":"(?:\.\./)+(?=AppData/Local/Temp/frg_verify_file\.frag")', '"rel":"UP/', text)
    return text.splitlines()

def report_diff(a_text, a_dir, b_text, b_dir):
    d = difflib.unified_diff(norm_report(a_text, a_dir), norm_report(b_text, b_dir), lineterm='', n=0)
    return [l for l in d if not l.startswith(('---', '+++', '@@'))]

# ---------------------------------------------------------------- the steps

class Ctx:
    def __init__(self, a, b, out, args):
        self.a, self.b, self.out, self.args = a, b, out, args
        self.nums = [f'{n:02d}' for n in range(a, b + 1)]
        self.snap = out / 'snap' / 'gpud-course'
        self.status_name = f'STATUS-{a:02d}-{b:02d}.md'
        self.user = user_regex(os.environ['USERNAME'])

def need_snap(ctx):
    if not ctx.snap.is_dir(): raise SystemExit(f'no snapshot at {ctx.snap}: run the snap step first')

def step_snap(ctx):
    if ctx.snap.exists(): raise SystemExit(f'{ctx.snap} exists: give a fresh --out (nothing is overwritten)')
    n, newest, name = 0, 0.0, ''
    for rel, f in sorted(files(C).items()):
        (ctx.snap / rel).parent.mkdir(parents=True, exist_ok=True); shutil.copy2(f, ctx.snap / rel); n += 1
        if f.stat().st_mtime > newest: newest, name = f.stat().st_mtime, rel
    return True, [f'{n} files copied; newest {time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(newest))} {name}'], []

def step_rebuild(ctx):
    need_snap(ctx)
    from wintools import Lock
    lines, left, ok, log = [], [], True, []
    for n in ctx.nums:
        code, t = run([PY, __file__, '--_ship', ctx.snap, n])
        log.append(f'$ ship {n}\n[exit {code}]\n{t}'); ok &= code == 0
        lines.append(f'ship {n}: exit {code}: {last(t)}')
    for n in ctx.nums + [f'{ctx.b + 1:02d}']:
        L = B / 'lessons' / n
        if not (L / 'lesson.md').exists(): lines.append(f'page {n}: no lesson.md in the bundle'); continue
        with Lock(f'{SCRATCH_DIR}/page-build.lock'):
            code, t = run([PY, K / 'lesson.py', L, ctx.snap])
        log.append(f'$ lesson.py {n}\n[exit {code}]\n{t}'); ok &= code == 0
        lines.append(f'page {n}: exit {code}: {last(t)}')
        code, t = run([PY, K / 'check_sigs.py', ctx.snap, L])
        log.append(f'$ check_sigs {n}\n[exit {code}]\n{t}'); ok &= code == 0
        lines.append(f'check_sigs {n}: exit {code}: {last(t)[:160]}')
    pages = [p.name for n in ctx.nums for p in (ctx.snap / 'lessons').glob(f'{n}-*.html')]
    for tool in ('check_diagrams.py', 'check_prose.py', 'check_api_names.py'):
        code, t = run([PY, '-B', 'tools/' + tool], cwd=ctx.snap)
        log.append(f'$ {tool}\n[exit {code}]\n{t}'); ok &= code == 0
        mine = [l for l in t.splitlines() if any(p in l for p in pages) or 'flagged' in l] if 'api' in tool else []
        lines.append(f'{tool}: exit {code}: {last(t)[:160]}' + ''.join(f'\n    {l[:200]}' for l in mine))
    a, b, d = tree_diff(ctx.snap, C, lambda r: any(r.startswith(f'lessons/renders/{n}/') for n in ctx.nums))
    if a or b or d:
        ok = False
        lines.append(f'renders shipped now vs the live course: only now {a[:10]}, only live {b[:10]}, differ {d[:10]}')
        left.append('the live course renders are behind the bundle: run ship_one.py for the lessons above, then rerun')
    else: lines.append(f'renders/{ctx.nums[0]}..{ctx.nums[-1]} shipped now = the live course (0 differences)')
    (ctx.out / 'rebuild.log').write_text('\n'.join(log), encoding='utf-8')
    return ok, lines, left

SITE_RUNS = [['tools/make_terms.py'], ['tools/make_terms.py', '--check'], ['tools/navigation.py', '--write'],
             ['tools/navigation.py'], ['tools/make_reviews.py'], ['tools/make_reviews.py', '--check'],
             # the index after the reviews: make_reviews rewrites review pages the search index reads (4 December)
             ['tools/make_site_index.py'], ['tools/make_site_index.py', '--check']]

def step_site(ctx):
    need_snap(ctx)
    lines, left, ok, log = [], [], True, []
    runs = [[PY, '-B'] + r for r in SITE_RUNS] + [[PY, F / 'heavy.py', PY, '-B', 'tools/check_pages.py'],
                                                  [PY, '-B', F / 'style4/linkcheck.py', ctx.snap]]
    for r in runs:
        code, t = run(r, cwd=ctx.snap)
        name = ' '.join(str(x) for x in r[2:] if 'python' not in str(x).lower() and str(x) != '-B')
        log.append(f'$ {name}\n[exit {code}]\n{t}'); ok &= code == 0
        lines.append(f'{name}: exit {code}: {last(t)[:170]}')
    empty = []
    for n in ctx.nums:
        for p in (ctx.snap / 'lessons').glob(f'{n}-*.html'):
            k = bottom_nav_links(p.read_text(encoding='utf-8'))
            if not k: empty.append(f'{p.name} ({k})')
    ok &= not empty
    lines.append(f'bottom-nav filled on pages {ctx.nums[0]}..{ctx.nums[-1]}' if not empty else f'bottom-nav EMPTY: {empty}')
    a, b, d = tree_diff(ctx.snap, C, lambda r: not later_lesson(r, ctx.b))
    lines.append(f'snapshot after rebuild and site writers vs the live course (pages, renders and fixits of lessons after '
                 f'{ctx.nums[-1]} aside): only snapshot {len(a)}, only live {len(b)}, '
                 f'differ {len(d)}' + ''.join(f'\n    {x}' for x in (['only snapshot: ' + r for r in a] +
                                                                    ['only live: ' + r for r in b] + ['differ: ' + r for r in d])[:40]))
    if a or b or d:
        ok = False
        left.append('the live course is not up to date with its own builders: run build_one/ship_one and the site '
                    'writers in the course for the files above (or explain each), then take a new snapshot')
    # page B+1 is left out above, but the rebuild made it for fixit Ba: both copies must show it (TR2 G3)
    ids, nxt = fixit_ids(ctx.b), f'{ctx.b + 1:02d}'
    for root, where in ((ctx.snap, 'snapshot'), (C, 'live')):
        pages = sorted((root / 'lessons').glob(f'{nxt}-*.html'))
        miss = fixit_missing(pages[0].read_text(encoding='utf-8'), ids) if pages else ids
        ok &= not miss
        lines.append(f'{where} page {nxt} shows fixit {", ".join(ids) or "(none declared)"}' if not miss else
                     f'{where} page {nxt} ({pages[0].name if pages else "missing"}) does NOT show fixit {", ".join(miss)}')
    if not ok and any('does NOT show fixit' in l for l in lines):
        left.append(f'build page {nxt} in the course (build_one.py {nxt}) so it shows the fixits above, then rerun')
    (ctx.out / 'site.log').write_text('\n'.join(log), encoding='utf-8')
    return ok, lines, left

def item1_lesson(ctx, n):
    d = ctx.out / 'item1'; d.mkdir(exist_ok=True)
    env = {**os.environ, 'TRACES_OUT': str(d / f'{n}-traces.out')}
    tools = [('traces', [PY, F / 'heavy.py', PY, F / 'traces.py', n], env),
             ('blockscan', [PY, F / 'style4/blockscan.py', n], None), ('leaks', [PY, F / 'style4/leaks.py', n], None),
             ('shipscan', [PY, F / 'style4/shipscan.py', n], None), ('prescan', [PY, F / 'style4/prescan.py', n], None)]
    res = {}
    for name, cmd, e in tools:
        code, t = run(cmd, cwd=ctx.out, env=e)
        (d / f'{n}-{name}.txt').write_text(f'exit {code}\n{t}', encoding='utf-8')
        res[name] = (code, t)
    return n, res

def step_item1(ctx):
    rows, left, ok = [], [], True
    with ThreadPoolExecutor(2) as ex:   # at most 2 lessons at once (heavy.py's four slots are shared)
        results = list(ex.map(lambda n: item1_lesson(ctx, n), ctx.nums))
    rows.append('| lesson | traces | held | blockscan | leaks | shipscan | prescan hits |')
    rows.append('|---|---|---|---|---|---|---|')
    judge = []
    for n, r in results:
        tc, tt = r['traces']; held = re.findall(r'answer: (\d+) checks held, (\d+) failed', tt)
        bc, bt = r['blockscan']; lc, lt = r['leaks']; sc, st = r['shipscan']; pc, pt = r['prescan']
        ok &= tc == 0 and bc == 0
        nleak = re.search(r'(\d+) answer lines outside', lt)
        nship = sum(int(x) for x in re.findall(r'^\S+: (\d+)$', st, re.M))
        npre = sum(1 for l in pt.splitlines() if l.strip() and not l.startswith(('=====', '--')))
        rows.append(f'| {n} | {last(tt) if tc == 0 else "**" + last(tt) + "**"} | '
                    f'{" + ".join(f"{h}/{f} failed" for h, f in held) or "-"} | {last(bt)} | '
                    f'{nleak.group(1) if nleak else last(lt)[:40]} | {nship} | {npre} |')
        if (nleak and nleak.group(1) != '0') or nship or npre: judge.append(n)
    if judge:
        left.append(f'judge every leaks/shipscan/prescan hit of lessons {" ".join(judge)} against reports/win/NN-WRITER.md '
                    f'and NN-REVIEW.md (OUT/item1/NN-<tool>.txt)')
    return ok, rows, left

def step_scan(ctx):
    need_snap(ctx)
    out, counts, ok = [], {'shipped': 0, 'EMPTY': 0, 'FORBIDDEN': 0, 'ACCOUNT': 0, 'HIT': 0, 'LOADER': 0, 'PAGE': 0,
                           'SH2PY': 0}, True
    def text(p): return as_text(p.read_bytes())
    for n in ctx.nums:
        out.append(f'===== {n}')
        R = ctx.snap / 'lessons/renders' / n
        shipped = sorted(f for f in R.rglob('*') if f.is_file()); counts['shipped'] += len(shipped)
        for f in shipped:
            rel = f.relative_to(ctx.snap).as_posix()
            if f.stat().st_size == 0: out.append(f'EMPTY {rel}')
            if FORBIDDEN.search(f.name): out.append(f'FORBIDDEN {rel}')
        for f in shipped + sorted(x for d in ctx.snap.glob(f'originals/fixit/{n}?-*') for x in d.rglob('*') if x.is_file()):
            a = account_hit(f.read_bytes(), ctx.user)
            if a: out.append(f'ACCOUNT {f.relative_to(ctx.snap).as_posix()}: {a!r}')
            for i, line in enumerate((text(f) or '').splitlines(), 1):
                if P2.search(line): out.append(f'HIT {f.relative_to(ctx.snap).as_posix()}:{i}: {line.strip()[:220]}')
                if SH2PY in line: out.append(f'SH2PY {f.relative_to(ctx.snap).as_posix()}:{i}: {line.strip()[:220]}')
        bl = B / 'lessons' / n
        for f in sorted(list((bl / 'renders').rglob('*.out')) + list((bl / 'sim').rglob('*.out'))):
            for i, line in enumerate((text(f) or '').splitlines(), 1):
                if 'forced disabled' in line or 'Loader Message' in line: out.append(f'LOADER {f.as_posix()}:{i}: {line.strip()[:200]}')
        for page in ctx.snap.glob(f'lessons/{n}-*.html'):
            for i, line in enumerate(page_text(page).splitlines(), 1):
                for m in P3.finditer(line):
                    out.append(f'PAGE {page.name}:{i}: [{m.group(0)}] {line[max(0, m.start() - 90):m.end() + 90].strip()}')
    for l in out:
        k = l.split(' ', 1)[0]
        if k in counts: counts[k] += 1
    (ctx.out / 'scan.out').write_text('\n'.join(out) + '\n', encoding='utf-8')
    ok = not (counts['EMPTY'] or counts['FORBIDDEN'] or counts['ACCOUNT'] or counts['LOADER'] or counts['SH2PY'])
    per = {}
    for l in out:
        m = re.match(r'(HIT|PAGE) (?:lessons/renders/|originals/fixit/)?(\d+)', l)
        if m: per.setdefault(m.group(2), []).append(m.group(1))
    lines = [f'{counts["shipped"]} shipped files in renders/{ctx.nums[0]}..{ctx.nums[-1]}; empty {counts["EMPTY"]}, '
             f'forbidden {counts["FORBIDDEN"]}; account name {counts["ACCOUNT"]}; loader lines {counts["LOADER"]}; '
             f'renders/fixit grep hits {counts["HIT"]}; '
             f'page hits {counts["PAGE"]}; sh2py lines {counts["SH2PY"]}',
             'hits per lesson: ' + (', '.join(f'{k} {v.count("HIT")}/{v.count("PAGE")}' for k, v in sorted(per.items())) or 'none')
             + ' (renders/page)']
    left = ['judge every HIT and PAGE line in OUT/scan.out (accepted ones: the writers\' and reviewers\' reports, '
            'COORDINATOR.md)'] if counts['HIT'] or counts['PAGE'] else []
    return ok, lines, left

def step_pictures(ctx):
    need_snap(ctx)
    lines, total, missing = [], 0, []
    for n in ctx.nums:
        for page in ctx.snap.glob(f'lessons/{n}-*.html'):
            srcs = sorted(set(re.findall(r'<img[^>]*\bsrc="([^"]+)"', page.read_text(encoding='utf-8'))))
            rp = Path(REPORTS_DIR) / 'win' / f'{n}-WRITER.md'
            rep = rp.read_text(encoding='utf-8') if rp.exists() else ''
            if not srcs: lines.append(f'{n} (no pictures)')
            for s in srcs:
                f = (page.parent / s)
                if not f.exists(): missing.append(f'{n} {s}'); continue
                total += 1
                lines.append(f'{n} {f.name} {time.strftime("%m-%d %H:%M", time.localtime(f.stat().st_mtime))} '
                             f'{f.stat().st_size} {"named in report" if f.name in rep or f.stem in rep else "not named in report"}')
    (ctx.out / 'pictures.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')
    head = [f'{total} pictures on pages {ctx.nums[0]}..{ctx.nums[-1]} (OUT/pictures.txt); missing: {missing or "none"}']
    left = ['compare each GPU render made before this batch with a fresh render here, every channel of every pixel '
            '(numpy; not ImageChops.difference(RGBA).getbbox(), which reads alpha only in Pillow 13)'] if total else []
    return not missing, head, left

def step_docs(ctx):
    need_snap(ctx)
    lines = []
    for f in sorted((ctx.snap / 'docs').glob('*.md')) + [ctx.snap / 'CHECKPOINT-STATUS.md']:
        if f.exists():
            k = sum(1 for l in f.read_text(encoding='utf-8').splitlines() if DOCS.search(l))
            if k: lines.append(f'{f.relative_to(ctx.snap).as_posix()}: {k} lines')
    return True, ['Linux-word lines (linux|.sh|g++|apt |ubuntu) per file: ' + ('; '.join(lines) or 'none')], \
        ['update docs/TODO.md, docs/STATUS.md, docs/NOTES.md, CHECKPOINT-STATUS.md for this batch, regenerate their html '
         '(tools/make_docs.py), judge any new grep line (counts above vs the last end check)']

def step_strays(ctx):
    found = []
    for pat in ('shadertool/build', 'frg/build'):
        if (C / pat).exists(): found.append(pat)
    for f in C.rglob('*'):
        rel = f.relative_to(C).as_posix()
        if rel.startswith('.git/'): continue
        if f.name == '__pycache__' or f.name == '.frg_check.png' or f.name.endswith(('.bak', '.orig', '~', '.tmp')):
            found.append(rel)
    return not found, [f'strays in the live course: {found or "none"}'], \
        ([f'move each stray to {SCRATCH_DIR}/trash/<batch>/ (never delete)'] if found else [])

def step_verify(ctx):
    need_snap(ctx)
    import wintools
    dst = ctx.out / 'course'
    if ctx.args.verify_reuse:   # compare again only: the run's exit line from OUT/verify.txt, its report as it is
        m = re.match(r'exit (-?\d+), (\d+) s, copied (\d+) files', (ctx.out / 'verify.txt').read_text(encoding='utf-8'))
        code, secs, n = int(m.group(1)), int(m.group(2)), int(m.group(3))
    else:
        if dst.exists(): raise SystemExit(f'{dst} exists: VerifyWindows runs on a fresh copy only')
        shutil.copytree(ctx.snap, dst)
        n = sum(1 for f in dst.rglob('*') if f.is_file())
        env = wintools.bat_env({'FRG_NO_RECORD': '1'})
        # env.sh's tooling-only NoDefaultCurrentDirectoryInExePath; a learner's prompt has not got it (cmd must find the .bat)
        for k in [k for k in env if k.upper() == 'NODEFAULTCURRENTDIRECTORYINEXEPATH']: del env[k]
        t0 = time.time()
        code, t = run([PY, F / 'heavy.py', 'cmd', '/c', str(dst / 'VerifyWindows.bat').replace('/', '\\'),
                       '--references', REF_DIR.replace('/', '\\')], cwd=dst, env=env, timeout=7200)
        secs = round(time.time() - t0)
        (ctx.out / 'verify.txt').write_text(f'exit {code}, {secs} s, copied {n} files\n{t}', encoding='utf-8')
    rep = dst / 'windows-report.txt'
    lines = [f'VerifyWindows.bat --references: exit {code}, {secs} s, {n} files in the copy']
    ok = code == 0 and rep.exists()
    if ctx.args.ref_report and rep.exists():
        ref = Path(ctx.args.ref_report).resolve()   # absolute: a bare file name's parent '.' would be blanked in the report
        d = report_diff(ref.read_text(encoding='utf-8', errors='replace'), ref.parent,
                        rep.read_text(encoding='utf-8', errors='replace'), dst)
        ok &= not d
        lines.append(f'report against {ref.as_posix()}: {len(d)} differing lines' + ''.join(f'\n    {x[:200]}' for x in d[:40]))
    elif not rep.exists(): lines.append('no windows-report.txt')
    else: lines.append('no --ref-report: report not compared')
    return ok, lines, ([] if ok else ['read OUT/verify.txt and OUT/course/windows-report.txt: each difference is a finding'])

def step_git(ctx):
    need_snap(ctx)
    view = git_view(VDK)
    a, b, d = map_diff(view, files(ctx.snap))
    lines = [f'what git would commit ({VDK.as_posix()}/course, working tree) vs the snapshot: only in git {len(a)}, '
             f'only in the snapshot {len(b)}, differ {len(d)}'
             + ''.join(f'\n    {x}' for x in (['only in git: ' + r for r in a] + ['only in the snapshot: ' + r for r in b]
                                              + ['differ: ' + r for r in d])[:40])]
    problems = commit_problems(view, ctx.b, ctx.user)
    lines.append(f'what git would commit: lesson pages 01..{ctx.nums[-1]}, no trace file, no .sh under renders/01..'
                 f'{ctx.nums[-1]}, no .tmp, no account name, no sh2py line: ' + ('clean' if not problems else
                                                         f'{len(problems)} problems' + ''.join(f'\n    {x}' for x in problems[:40])))
    ref = {'reference/' + r: p for r, p in git_view(VDK, 'reference').items()}   # committed too (TR2 G1)
    rp = file_problems(ref, ctx.user)
    lines.append(f'what git would commit under reference/ ({len(ref)} files): no .tmp, no account name: ' +
                 ('clean' if not rp else f'{len(rp)} problems' + ''.join(f'\n    {x}' for x in rp[:40])))
    problems += rp
    status = Path(ctx.args.status).resolve() if ctx.args.status else None
    if status and 'VERIFY_RESULT' in status.read_text(encoding='utf-8'): problems.append('VERIFY_RESULT')
    if status: lines.append(f'tag message {status.as_posix()}: ' + ('still holds VERIFY_RESULT' if 'VERIFY_RESULT' in problems
                                                                    else 'no VERIFY_RESULT left'))
    if a or b or d or problems:
        return False, lines, ['the course or reference/ is not what the end checks checked: bring the live course and '
                              'the snapshot into step, clear reference/ of the files above (or explain each), then rerun '
                              '--steps git; commit nothing before']
    tag = f'lessons-{ctx.nums[0]}-{ctx.nums[-1]}'; r = VDK.as_posix()
    lines.append('commands for the coordinator, after reading the summary (this step commits and tags nothing):\n'
                 f'    git -C {r} add -A course reference\n'
                 f'    git -C {r} status --short   (reference/ is not compared: unstage what the next batch changed, '
                 f'git -C {r} restore --staged -- PATH)\n'
                 f'    python3 {Path(__file__).as_posix()} --lessons {ctx.a}-{ctx.b} --out {ctx.out.as_posix()} '
                 f'--steps staged   (what is staged = the snapshot; read-only)\n'
                 f'    git -C {r} commit -m "Lessons {ctx.nums[0]}-{ctx.nums[-1]} redone on Windows"\n'
                 f'    git -C {r} tag -a {tag} --cleanup=verbatim -F {status.as_posix() if status else ctx.status_name}')
    if not status: lines.append('no --status: NOT OK until the tag message is given (TR2 S3)')
    return bool(status), lines, ([] if status else [f'write {ctx.status_name} (item 9: toolchain, checks with results, '
                                                    f'Open): the tag message; rerun --steps git --status FILE'])

def step_staged(ctx):
    """After `git add` (and any `restore --staged`), before `git commit`: the index under course/ against the snapshot,
    blob for blob (git hash-object --no-filters without -w: read-only; .gitattributes is `* -text`). A file of a later
    lesson may instead be staged as HEAD has it (the overlap rule). Page B+1 as staged must show fixit Ba (TR2 G4, G3)."""
    need_snap(ctx)
    snap = files(ctx.snap); rels = sorted(snap)
    want = dict(zip(rels, git(VDK, 'hash-object', '--no-filters', '--stdin-paths',
                              stdin=''.join(snap[r].as_posix() + '\n' for r in rels).encode()).split()))
    idx, conflicts = {}, []
    for e in git(VDK, 'ls-files', '-s', '-z', 'course').split('\0'):
        if not e: continue
        meta, path = e.split('\t', 1)
        if meta.split()[2] != '0': conflicts.append(path)
        idx[path[len('course/'):]] = meta.split()[1]
    try: head = {e.split('\t', 1)[1][len('course/'):]: e.split()[2] for e in git(VDK, 'ls-tree', '-r', '-z', 'HEAD', 'course')
                 .split('\0') if e}
    except SystemExit: head = {}    # no commit yet
    bad = []
    for rel in sorted(idx.keys() | want.keys()):
        got = idx.get(rel)
        if got == want.get(rel) or (later_lesson(rel, ctx.b) and got == head.get(rel)): continue
        bad.append(f'{rel}: staged {(got or "nothing")[:10]}, snapshot {(want.get(rel) or "nothing")[:10]}'
                   + (f', HEAD {(head.get(rel) or "nothing")[:10]} (a later lesson)' if later_lesson(rel, ctx.b) else ''))
    ids, nxt = fixit_ids(ctx.b), f'{ctx.b + 1:02d}'
    for rel in [r for r in idx if re.fullmatch(rf'lessons/{nxt}-[^/]+\.html', r)]:
        miss = fixit_missing(git(VDK, 'cat-file', 'blob', idx[rel]), ids)
        if miss: bad.append(f'{rel} as staged does NOT show fixit {", ".join(miss)}')
    lines = [f'staged under course/ ({len(idx)} files) vs the snapshot ({len(want)}): {len(bad)} differences'
             + ''.join(f'\n    {x}' for x in bad[:40]) + (f'\n    unmerged: {conflicts[:10]}' if conflicts else '')]
    # the step_git file checks on the bytes as staged: reference/ is not compared with anything, so a file changed or
    # added there after the git step is checked only here (TR2-RECHECK NEW-S3); course/ also for sh2py's trailer (NEW-S2)
    for top, shipped in (('course', True), ('reference', False)):
        probs, k = [], 0
        for path, data in staged_blobs(top): probs += file_problems({path: data}, ctx.user, shipped); k += 1
        lines.append(f'staged under {top}/ ({k} files): no .tmp, no account name' + (', no sh2py line' if shipped else '')
                     + ': ' + ('clean' if not probs else f'{len(probs)} problems' + ''.join(f'\n    {x}' for x in probs[:40])))
        bad += probs
    ok = not bad and not conflicts
    return ok, lines, ([] if ok else ['what is staged is not what the end checks checked: git add or restore --staged '
                                      'the files above, then rerun --steps staged; commit nothing before'])

STEP_FN = {'snap': step_snap, 'rebuild': step_rebuild, 'site': step_site, 'item1': step_item1, 'scan': step_scan,
           'pictures': step_pictures, 'docs': step_docs, 'strays': step_strays, 'verify': step_verify, 'git': step_git,
           'staged': step_staged}

def write_summary(ctx):
    res = ctx.out / 'results'
    parts, left = [f'# endcheck {ctx.nums[0]}-{ctx.nums[-1]} ({time.strftime("%Y-%m-%d %H:%M")})\n'], []
    for s in STEPS:
        f = res / f'{s}.md'
        if f.exists():
            t = f.read_text(encoding='utf-8'); body, _, l = t.partition('\nLEFT:\n')
            parts.append(body); left += [x for x in l.splitlines() if x.strip()]
    left.append('item 9: STATUS file, the tag message (toolchain line, these checks with their results, the Open list '
                'from COORDINATOR.md)')
    parts.append('## Left for a person\n' + '\n'.join(f'- {x}' for x in dict.fromkeys(left)) + '\n')
    (ctx.out / 'summary.md').write_text('\n'.join(parts), encoding='utf-8')

def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--lessons'); ap.add_argument('--out'); ap.add_argument('--steps', default=','.join(STEPS[:-1]))   # staged: after git add only
    ap.add_argument('--status'); ap.add_argument('--ref-report')
    ap.add_argument('--verify-reuse', action='store_true',
                    help='verify step: do not run VerifyWindows again; compare OUT/course/windows-report.txt only')
    ap.add_argument('--selftest', metavar='DIR')
    args = ap.parse_args()
    if args.selftest: return selftest(Path(args.selftest))
    if not (args.lessons and args.out): ap.error('--lessons A-B and --out DIR are required')
    m = re.fullmatch(r'(\d+)-(\d+)', args.lessons)
    if not m or int(m.group(1)) > int(m.group(2)): ap.error('--lessons A-B, A <= B')
    out = Path(args.out).resolve()   # absolute: steps run programs with cwd inside OUT (verify), and a relative OUT then points nowhere
    if out.resolve().is_relative_to(C.resolve()) or out.resolve().is_relative_to(B.resolve()):
        ap.error('--out must not be inside the course or the bundle')
    (out / 'results').mkdir(parents=True, exist_ok=True)   # after the guard: a refused --out gets no folder
    ctx = Ctx(int(m.group(1)), int(m.group(2)), out, args)
    steps = [s.strip() for s in args.steps.split(',') if s.strip()]
    bad = [s for s in steps if s not in STEP_FN]
    if bad: ap.error(f'unknown steps {bad}; known: {STEPS}')
    all_ok = True
    for s in [s for s in STEPS if s in steps]:
        t0 = time.time(); print(f'[{time.strftime("%H:%M:%S")}] {s} ...', flush=True)
        ok, lines, left = STEP_FN[s](ctx)
        all_ok &= ok
        body = f'## {s}: {"ok" if ok else "NOT OK"} ({round(time.time() - t0)} s)\n' + '\n'.join(lines) + '\n'
        (out / 'results' / f'{s}.md').write_text(body + '\nLEFT:\n' + '\n'.join(left) + '\n', encoding='utf-8')
        print(body, flush=True)
        write_summary(ctx)
    print(f'summary: {out / "summary.md"}; {"all mechanical checks ok" if all_ok else "SOMETHING FAILED"}')
    return 0 if all_ok else 1

# ---------------------------------------------------------------- self-test: every check bites on a planted fault

def selftest(d):
    if d.exists() and any(d.iterdir()): raise SystemExit(f'{d} is not empty: give a fresh folder')
    d.mkdir(parents=True, exist_ok=True)
    n = 0
    def check(cond, what):
        nonlocal n
        assert cond, what
        n += 1; print(f'  ok  {what}')
    name = 'someuser'; user = user_regex(name)
    stamped = 'print(1)\n# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: ' + '0' * 40 + '\n'
    # sh2py's docstring sentence as sh2py wraps it (TR3 G2); a path held open with no sharing for s seconds (TR3 G3)
    docsent = '"""x.\nConverted by\nsh2py.py from the script of the same name."""\nprint(1)\n'
    def hold_open(path, s):
        import ctypes, threading
        from ctypes import wintypes
        k32 = ctypes.WinDLL('kernel32', use_last_error=True); k32.CreateFileW.restype = wintypes.HANDLE
        k32.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, wintypes.LPVOID, wintypes.DWORD,
                                    wintypes.DWORD, wintypes.HANDLE]
        h = k32.CreateFileW(str(path), 0x80000000, 0, None, 3, 0x80, None)    # GENERIC_READ, share mode 0, OPEN_EXISTING
        assert h not in (None, wintypes.HANDLE(-1).value), ctypes.get_last_error()
        try: path.read_bytes(); raise AssertionError(f'{path} is not held')
        except PermissionError: pass
        threading.Timer(s, k32.CloseHandle, [h]).start()
    # snapshot exclusions
    for rel, want in (('frg/build/x.obj', True), ('tools/__pycache__/a.pyc', True), ('progress/session.json', True),
                      ('lessons/x/.frg_check.png', True), ('shadertool/build/a', True), ('lessons/01-a.html', False),
                      ('lessons/renders/02/make.py', False)):
        check(excluded(rel) == want, f'excluded({rel}) == {want}')
    # a clean fake course for lessons 02-03 (pages 01..03)
    def course(root):
        for p, t in (('lessons/01-a.html', 'a'), ('lessons/02-b.html', 'b'), ('lessons/03-c.html', 'c'),
                     ('lessons/renders/02/x.out', 'ok\n'), ('lessons/renders/41/old.sh', 'later lesson\n'),
                     ('frg/src/a.cpp', 'std::string p = "C:\\\\Users\\\\you\\\\x"; // CFArrayAppendValue\n')):
            (root / p).parent.mkdir(parents=True, exist_ok=True); (root / p).write_text(t, encoding='utf-8')
        return root
    status = d / 'STATUS-02-03.md'; status.write_text('status\n', encoding='utf-8')
    def tree(tag, plant=None):
        root = course(d / tag / 'gpud-course')
        if plant: plant(root)
        return root
    root = tree('clean')
    check(commit_problems(files(root), 3, user) == [], 'clean course: nothing a commit must not hold (placeholder path, '
          '.sh of a later lesson)')
    plants = {'missing page': (lambda r: (r / 'lessons/02-b.html').unlink(), 'lesson pages'),
              '.sh in range': (lambda r: (r / 'lessons/renders/03').mkdir() or (r / 'lessons/renders/03/run.sh').write_text('x'), '.sh file'),
              'trace file': (lambda r: (r / 'lessons/renders/02/traces.cpp').write_text('x'), 'trace file'),
              '.tmp of a died write (TR2 E2)': (lambda r: (r / 'lessons/02-b.html.77.tmp').write_text('half'), '.tmp file'),
              'account path': (lambda r: (r / 'lessons/renders/02/y.out').write_text('C:\\Users\\bob\\AppData\\x'), 'account name'),
              'account name': (lambda r: (r / 'lessons/renders/02/z.out').write_text(f'by {name} today'), 'account name'),
              'account name UTF-16': (lambda r: (r / 'lessons/renders/02/z16.out').write_text(f'by {name} today', encoding='utf-16'), 'account name'),
              'account path cp1252': (lambda r: (r / 'lessons/renders/02/c.out').write_bytes('café C:\\Users\\bob\\AppData'.encode('cp1252')), 'account name'),
              'account name in a binary': (lambda r: (r / 'lessons/renders/02/b.spv').write_bytes(b'\0\3' + name.encode() + b'\0'), 'account name'),
              'wide Users\\<name>, no BOM': (lambda r: (r / 'lessons/renders/02/w.bin').write_bytes(b'\0' + f'x\\Users\\{name}x'.encode('utf-16-le')), 'account name'),
              "sh2py's trailer in a shipped .py (TR2-RECHECK NEW-S2)": (lambda r: (r / 'lessons/renders/02/make.py').write_text(stamped), 'sh2py line'),
              "sh2py's docstring sentence in a shipped .py (TR3 G2)": (lambda r: (r / 'lessons/renders/02/doc.py').write_text(docsent),
                                                                      'sh2py line in lessons/renders/02/doc.py:3'),
              "a learner's fixit copy, force-added": (lambda r: (r / 'fixit/02a-x').mkdir(parents=True) or (r / 'fixit/02a-x/main.cpp').write_text('x'), "a learner's own files"),
              "a learner's MyTests.cpp, force-added": (lambda r: (r / 'testing/52-x').mkdir(parents=True) or (r / 'testing/52-x/MyTests.cpp').write_text('x'), "a learner's own files"),
              'a changed review-log.md': (lambda r: (r / 'NOTEBOOK').mkdir(exist_ok=True) or (r / 'NOTEBOOK/review-log.md').write_text('changed'), 'review-log.md changed')}
    for i, (what, (plant, word)) in enumerate(plants.items()):
        p = commit_problems(files(tree(f'plant{i}', plant)), 3, user)
        check(any(word in x for x in p), f'bite: planted {what} -> {[x for x in p if word in x][:1]}')
    # TR2-RECHECK NEW-S4: a cache .tmp of a concurrent checkstage run counts only when it is still there 2 s later
    import threading
    rel = 'reference/lessonkit/cache/every.tsv.4242.tmp'; t = d / 'cachetmp' / rel
    t.parent.mkdir(parents=True); t.write_text('half')
    threading.Timer(0.5, t.unlink).start()
    check(file_problems({rel: t}, user) == [], 'a cache .tmp gone within 2 s (a concurrent write): no problem, no crash')
    t.write_text('half')
    check(file_problems({rel: t}, user) == [f'.tmp file: {rel}'], 'bite: a cache .tmp still there 2 s later: a problem')
    check(file_problems({rel: b'half'}, user) == [f'.tmp file: {rel}'], 'bite: a cache .tmp as staged: a problem')
    check(file_problems({'reference/lessons/21/make.py': stamped.encode()}, user) == [],
          "sh2py's trailer under reference/ (the bundle keeps it): no problem")
    check(file_problems({'reference/lessons/21/make.py': docsent.encode()}, user) == [],
          "sh2py's docstring sentence under reference/ (the bundle keeps it): no problem")
    # TR3 G3: a cache file a concurrent run is replacing (os.replace: Windows refuses the read for a moment) is waited for
    cf = d / 'perm' / 'every.tsv'; cf.parent.mkdir(); cf.write_text('x')
    hold_open(cf, 1)
    check(file_problems({'reference/lessonkit/cache/every.tsv': cf}, user) == [],
          'a cache file another run holds for 1 s (PermissionError): waited for, no crash')
    # snapshot against live: equal trees, then a changed page, a missing file and an excluded stray
    other = course(d / 'live' / 'gpud-course')
    check(tree_diff(root, other) == ([], [], []), 'equal trees: no difference')
    (other / 'lessons/02-b.html').write_text('b rebuilt', encoding='utf-8'); (other / 'lessons/03-c.html').unlink()
    (other / 'frg/build').mkdir(parents=True); (other / 'frg/build/x.obj').write_text('x')
    check(tree_diff(root, other) == (['lessons/03-c.html'], [], ['lessons/02-b.html']),
          'bite: tree_diff finds a changed and a missing page, ignores an excluded frg/build')
    # T2: the site step leaves out pages, renders/NN and fixit/NNx of lessons after B (the next batch's writers)
    for rel, b, want in (('lessons/04-d.html', 3, True), ('lessons/03-c.html', 3, False), ('lessons/renders/41/old.sh', 3, True),
                         ('lessons/renders/03/a.out', 3, False), ('fixit/04a-fix/main.cpp', 3, True),
                         ('originals/fixit/04a-fix/main.cpp', 3, True), ('originals/fixit/03a-fix/main.cpp', 3, False),
                         ('fixit/03a-fix/main.cpp', 3, False), ('lessons/index.html', 3, False),
                         ('lessons/images/04-a.png', 3, False), ('frg/src/a.cpp', 3, False), ('lessons/100-x.html', 99, True),
                         ('fixit/100a-x/m.cpp', 99, True), ('lessons/99-x.html', 99, False)):
        check(later_lesson(rel, b) == want, f'later_lesson({rel}, {b}) == {want}')
    live2 = course(d / 'live2' / 'gpud-course')
    (live2 / 'lessons/renders/41/old.sh').write_text('rewritten\n'); (live2 / 'lessons/04-d.html').write_text('new')
    (live2 / 'fixit/04a-fix').mkdir(parents=True); (live2 / 'fixit/04a-fix/main.cpp').write_text('x')
    site_scope = lambda r: not later_lesson(r, 3)
    check(tree_diff(root, live2, site_scope) == ([], [], []) and tree_diff(root, live2) != ([], [], []),
          'site scope: the next batch\'s page, renders/41 and fixit 04a changed in live: no difference')
    (live2 / 'lessons/03-c.html').write_text('c changed')
    check(tree_diff(root, live2, site_scope) == ([], [], ['lessons/03-c.html']), 'bite: site scope still finds a batch page')
    # the git step: what git would commit in a fresh repo against the snapshot, a match, then a mismatch
    global VDK
    VDK0 = VDK
    try:
        VDK = d / 'repo'; course(VDK / 'course')
        (VDK / '.gitignore').write_text('/course/frg/build/\n__pycache__/\n')
        def git(*a): subprocess.run(['git', '-C', str(VDK)] + list(a), check=True, capture_output=True)
        git('init', '-q')
        (VDK / 'course/frg/build').mkdir(parents=True); (VDK / 'course/frg/build/x.obj').write_text('ignored')
        (VDK / 'course/gone.txt').write_text('x'); git('add', 'course/gone.txt'); (VDK / 'course/gone.txt').unlink()
        ctx = Ctx(2, 3, d / 'gitout', argparse.Namespace(status=str(status))); ctx.user = user
        course(ctx.snap)
        check(map_diff(git_view(VDK), files(ctx.snap)) == ([], [], []),
              'git view = snapshot (an ignored build file, a staged file deleted from the working tree: left out)')
        ok, lines, left = step_git(ctx)
        check(ok and f'tag -a lessons-02-03 --cleanup=verbatim -F {status.resolve().as_posix()}' in lines[-1],
              'git step on a match: ok, prints the commit and tag commands')
        ok, lines, left = step_git(Ctx(2, 3, ctx.out, argparse.Namespace(status=None)))
        check(not ok and 'no --status' in lines[-1], 'bite (TR2 S3): git step with no --status: NOT OK')
        (VDK / 'reference/lessons/21/sim').mkdir(parents=True)
        (VDK / 'reference/lessons/21/sim/upto.txt').write_text('loaded: C:/Users/bob/AppData/Local/Temp/frg_test21\n')
        ok, lines, left = step_git(ctx)
        check(not ok and any('reference/lessons/21/sim/upto.txt' in l for l in lines),
              'bite (TR2 G1): an account path under reference/: git step NOT OK, names the file')
        (VDK / 'reference/lessons/21/sim/upto.txt').write_text('loaded: C:/Users/you/AppData/Local/Temp/frg_test21\n')
        check(step_git(ctx)[0], 'reference/ with the placeholder C:/Users/you: git step ok')
        git('add', '-A', 'course')
        ok, lines, left = step_staged(ctx)
        check(ok and '0 differences' in lines[0], f'staged step after git add (no commit yet): ok, {lines[0]}')
        # TR2-RECHECK NEW-S3: reference/ as staged; NEW-S2: sh2py's trailer staged under course/
        git('add', '-A', 'reference')
        check(step_staged(ctx)[0], 'staged step with reference/ staged (the placeholder path): ok')
        acc = VDK / 'reference/lessons/21/sim/late.txt'; acc.write_text('C:/Users/bob/AppData/x\n'); git('add', '-A', 'reference')
        ok, lines, left = step_staged(ctx)
        check(not ok and any('account name or user folder in reference/lessons/21/sim/late.txt' in l for l in lines),
              'bite (NEW-S3): an account path staged under reference/ after the git step: staged step NOT OK')
        git('rm', '-q', '--cached', 'reference/lessons/21/sim/late.txt'); acc.unlink()
        for r in (VDK / 'course', ctx.snap): (r / 'lessons/renders/02/make.py').write_text(stamped)
        git('add', '-A', 'course')
        ok, lines, left = step_staged(ctx)
        check(not ok and '0 differences' in lines[0] and any('sh2py line in course/lessons/renders/02/make.py:2' in l
              for l in lines), "bite (NEW-S2): sh2py's trailer staged under course/: staged step NOT OK")
        for r in (VDK / 'course', ctx.snap): (r / 'lessons/renders/02/make.py').unlink()
        git('add', '-A', 'course')
        check(step_staged(ctx)[0], 'staged step clean again')
        # TR3 S2: a gitlink (a nested repo) staged under reference/: cat-file answers `<sha> missing`
        git('update-index', '--add', '--cacheinfo', '160000,' + 'a' * 40 + ',reference/nested')
        ok, lines, left = step_staged(ctx)
        check(not ok and any('staged object missing' in l and 'reference/nested' in l for l in lines),
              'bite (TR3 S2): a gitlink staged under reference/: staged step NOT OK, names it (no IndexError)')
        git('rm', '-q', '--cached', 'reference/nested')
        check(step_staged(ctx)[0], 'staged step clean again after the gitlink is unstaged')
        (VDK / 'course/lessons/02-b.html').write_text('changed after the git step'); git('add', '-A', 'course')
        ok, lines, left = step_staged(ctx)
        check(not ok and 'lessons/02-b.html: staged' in lines[0], 'bite (TR2 G4): a page changed and staged after the '
              'git step: staged step NOT OK')
        (VDK / 'course/lessons/02-b.html').write_text('changed'); (VDK / 'course/lessons/03-c.html').unlink()
        (VDK / 'course/new.txt').write_text('new')
        check(map_diff(git_view(VDK), files(ctx.snap)) == (['new.txt'], ['lessons/03-c.html'], ['lessons/02-b.html']),
              'bite: git view vs snapshot finds an extra, a missing and a differing file')
        ok, lines, left = step_git(ctx)
        check(not ok and 'only in git 1, only in the snapshot 1, differ 1' in lines[0]
              and not any('tag -a' in l for l in lines), f'bite: git step on a mismatch: NOT OK, no commands')
    finally: VDK = VDK0
    # VerifyWindows report comparison
    sw = SCRATCH_DIR.replace('/', '\\')
    ra = f'run {sw}\\end5\\course at 12:01:02, 1582 s\n  test 22: 1304 of 1305\n  0x7FF61234ABCD\n'
    rb = f'run {sw}\\prep\\E\\run\\course at 13:11:12, 1611 s\n  test 22: 1304 of 1305\n  0x7FF69999ABCD\n'
    check(report_diff(ra, Path(f'{SCRATCH_DIR}/end5/course'), rb, Path(f'{SCRATCH_DIR}/prep/E/run/course')) == [],
          'reports equal apart from folder, time, duration, address')
    rel = '{"lesson":2,"files":[{"rel":"%sAppData/Local/Temp/frg_verify_file.frag","content":"x"}]}\n'
    ra2 = 'Generated 04/12/2026 15:04:07.88\n' + ra + rel % ('../' * 7)
    rb2 = 'Generated 06/12/2026 12:17:33.68\n' + rb + rel % ('../' * 9)
    check(report_diff(ra2, Path(f'{SCRATCH_DIR}/end5/course'), rb2, Path(f'{SCRATCH_DIR}/prep/E/run/course')) == [],
          'reports equal apart from the Generated date and the temp shader\'s ../ depth')
    rd = rb2.replace('"content":"x"', '"content":"y"')
    check(len(report_diff(ra2, Path(f'{SCRATCH_DIR}/end5/course'), rd, Path(f'{SCRATCH_DIR}/prep/E/run/course'))) == 2,
          'bite: a real change on the temp shader\'s line still differs')
    re_ = rb2.replace('frg_verify_file.frag"', 'other.frag"')
    check(len(report_diff(ra2, Path(f'{SCRATCH_DIR}/end5/course'), re_, Path(f'{SCRATCH_DIR}/prep/E/run/course'))) == 2,
          'bite: another file\'s rel depth is not blanked')
    base = 'Folder: C:\\FRG\\course\nrun C:\\FRG\\course at 12:01:02\n  wrote C:\\Users\\you\\AppData\\Local\\Temp\\x.png\n'
    real = (f'Folder: {sw}\\E\\course\nrun {sw}\\E\\course at 13:11:12\n'
            '  wrote C:\\Users\\someone\\AppData\\Local\\Temp\\x.png\n')
    check(report_diff(base, Path('maintainer/baseline'), real, Path(f'{SCRATCH_DIR}/E/course')) == [],
          'the baseline (folder C:\\FRG\\course, user "you") equals a real run apart from folder and user')
    rc = rb.replace('1304 of 1305', '1303 of 1305')
    check(len(report_diff(ra, Path(f'{SCRATCH_DIR}/end5/course'), rc, Path(f'{SCRATCH_DIR}/prep/E/run/course'))) == 2,
          'bite: a changed count is a differing line')
    # scans
    for line, pat, want in (('see work/scratch/x', P2, True), ('g++ -O2', P2, True), ('./TestEngine.sh 5', P2, True),
                            ('TestEngine.bat 5', P2, False), ('LoadShaderCode("C:/a/sub/../gone.frag")', P2, False),
                            ('cd x && ./run', P2, True), ('runs on Linux', P3, True), ('cl /W4', P3, False),
                            ('shadertool.bat --file a.frag --headless --out a.png', P3, False), ('run it headless', P3, True),
                            ('--headless_surface', P3, True), ('VK_EXT_headless_surface', P3, True),
                            ('vkCreateHeadlessSurfaceEXT', P3, True), ('"../x.frag"', P3, False), ('./run', P3, True),
                            ('colour there.// i mod n', P3, False), ('docs say ubuntu', DOCS, True), ('build.bat', DOCS, False)):
        check(bool(pat.search(line)) == want, f'scan pattern on {line!r} -> {want}')
    # the scan and strays steps on a fake snapshot, bundle and live course (C and B pointed at them for the test)
    global C, B
    C0, B0 = C, B
    try:
        C, B = d / 'steps/live', d / 'steps/bundle'
        ctx = Ctx(2, 2, d / 'steps/out', None); ctx.user = user
        for p, t in (('lessons/02-b.html', '<p>cd sub/../x, then shadertool.bat --headless --out a.png</p>'),
                     ('lessons/renders/02/x.out', 'ok\n'), ('originals/fixit/02a-fix/main.cpp', 'int main() {}\n')):
            (ctx.snap / p).parent.mkdir(parents=True, exist_ok=True); (ctx.snap / p).write_text(t, encoding='utf-8')
        (B / 'lessons/02/renders').mkdir(parents=True); (B / 'lessons/02/renders/a.out').write_text('ok\n', encoding='utf-8')
        (C / 'tools').mkdir(parents=True); (C / 'tools/a.py').write_text('x\n', encoding='utf-8')
        ok, lines, left = step_scan(ctx)
        check(ok and 'empty 0, forbidden 0; account name 0; loader lines 0; renders/fixit grep hits 0; page hits 0' in lines[0],
              f'scan on a clean fake snapshot: ok, {lines[0]}')
        ok, lines, left = step_strays(ctx)
        check(ok and lines == ['strays in the live course: none'], 'strays on a clean fake live course: none')
        R = ctx.snap / 'lessons/renders/02'
        (R / 'empty.out').write_bytes(b''); (R / 'run.sh').write_text('x\n', encoding='utf-8')
        (R / 'w16.out').write_text(f'log of {name}\n', encoding='utf-16')
        (R / 'c1252.out').write_bytes('café: g++ -O2\n'.encode('cp1252'))
        (ctx.snap / 'originals/fixit/02a-fix/w.bin').write_bytes(b'\0\1' + 'C:\\Users\\Bob\\x'.encode('utf-16-le'))
        (B / 'lessons/02/sim').mkdir(); (B / 'lessons/02/sim/l.out').write_text('Loader Message: x\n', encoding='utf-16')
        (ctx.snap / 'lessons/02-b.html').write_text('<p>then ./TestEngine.sh on Linux</p>', encoding='utf-8')
        (R / 'make.py').write_text(stamped, encoding='utf-8'); (R / 'doc.py').write_text(docsent, encoding='utf-8')
        ok, lines, left = step_scan(ctx)
        scan = (ctx.out / 'scan.out').read_text(encoding='utf-8')
        check(not ok, f'bite: scan with planted faults is NOT OK: {lines[0]}')
        for want in ('EMPTY lessons/renders/02/empty.out', 'FORBIDDEN lessons/renders/02/run.sh',
                     f"ACCOUNT lessons/renders/02/w16.out: '{name}'", "ACCOUNT originals/fixit/02a-fix/w.bin: 'C:\\\\Users\\\\'",
                     'HIT lessons/renders/02/c1252.out:1: café: g++ -O2', 'sim/l.out:1: Loader Message: x',
                     'PAGE 02-b.html:1: [./]', 'PAGE 02-b.html:1: [.sh]', 'PAGE 02-b.html:1: [Linux]',
                     'SH2PY lessons/renders/02/make.py:2: # sh2py: sha1',
                     'SH2PY lessons/renders/02/doc.py:3: sh2py.py from the script of the same name'):
            check(want in scan, f'bite: scan.out has {want!r}')
        for rel in ('frg/build/x.obj', 'tools/__pycache__/a.pyc', 'tools/a.py.bak', 'lessons/.frg_check.png',
                    'lessons/02-b.html.77.tmp'):
            (C / rel).parent.mkdir(parents=True, exist_ok=True); (C / rel).write_bytes(b'x')
        ok, lines, left = step_strays(ctx)
        check(not ok and all(s in lines[0] for s in ("'frg/build'", "'tools/__pycache__'", "'tools/a.py.bak'",
                                                     "'lessons/.frg_check.png'", "'lessons/02-b.html.77.tmp'")),
              f'bite: strays found: {lines[0]}')
        # TR2 G3: the fixits page B+1 must show: its @fixit lines up to B, from the bundle's lesson.md
        (B / 'lessons/03').mkdir(parents=True); (B / 'lessons/03/lesson.md').write_text('t\n\n@fixit 02a\n@fixit 05a\n')
        check(fixit_ids(2) == ['02a'] and fixit_missing('<div id="fixit-02a"></div>', ['02a']) == []
              and fixit_missing('<p>02a</p>', ['02a']) == ['02a'], 'fixit_ids and fixit_missing (bite: a page without it)')
        # E1: an --out inside the course is refused before any folder is made
        argv0 = sys.argv; sys.argv = ['endcheck.py', '--lessons', '2-2', '--out', str(C / 'inside'), '--steps', 'docs']
        try: main(); refused = False
        except SystemExit as e: refused = e.code == 2
        finally: sys.argv = argv0
        check(refused and not (C / 'inside').exists(), 'bite: --out inside the course refused (exit 2), no folder made')
    finally: C, B = C0, B0
    check(bottom_nav_links('<div class="bottom-nav"></div>') == 0, 'bite: empty bottom-nav counts 0 links')
    check(bottom_nav_links('<div class="bottom-nav">\n<a href="a">x</a>\n<a href="b">y</a>\n</div>') == 2, 'filled bottom-nav: 2')
    check(bottom_nav_links('<main></main>') is None, 'no bottom-nav: None')
    print(f'selftest ok: {n} checks')
    return 0

if __name__ == '__main__':
    if sys.argv[1:2] == ['--_ship']:   # internal: ship_renders.ship_lesson for one lesson into a snapshot course
        course, lesson = sys.argv[2], sys.argv[3]
        sys.argv = ['ship_renders.py', course]; sys.path.insert(0, str(B / 'tools'))
        import ship_renders as S
        print(S.ship_lesson(S.BUNDLE / 'lessons' / lesson / 'renders', lesson), 'files shipped to', S.OUT / lesson)
        sys.exit(0)
    sys.exit(main())
