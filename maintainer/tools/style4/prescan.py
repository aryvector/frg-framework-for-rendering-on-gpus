"""prescan.py NN ...: a writer runs this before handing a lesson to review (4 December), after ship_one and build_one.
Every line it prints is a candidate finding: fix it, or say in the report why it is right. From END3's scan.py, plus
batch 1-2's repeat findings: a bare Python True/False in a run file, an unexplained SIGSEGV, a cache claim.
Item 2: lessons/renders/NN in the course: empty files, forbidden files, the account name, and every grep hit (file:line:
text); the course's fixit/NNx folders too (the learner reads them). Every .out under the bundle's lessons/NN/renders and
sim: "forced disabled" / "Loader Message". Item 3: the built page lessons/NN-*.html (fixits embedded), tags stripped:
every hit. The patterns, the account check and the text reader (UTF-16 with a BOM, UTF-8, cp1252) are endcheck's own
(AUDIT-TOOLS 5, 6 December), so a writer sees what the batch's end check will."""
import os, re, sys
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
sys.path.insert(0, f'{TOOLS_DIR}/endcheck')
from endcheck import P2, P3, FORBIDDEN, as_text, account_hit, user_regex, page_text
C = Path(COURSE_DIR); B = Path(f'{REF_DIR}/lessons')
EXTRA = re.compile(r'SIGSEGV|[Cc]ached? shader|shader cache')   # prescan's own page extras, beside endcheck's P3
TF = re.compile(r'(?<![\w"\'])(True|False)(?![\w"\'])')   # 19-REVIEW S5: a run file showed Python's ": True"
USER = user_regex(os.environ['USERNAME'])

def text(p): return as_text(p.read_bytes())

for n in sys.argv[1:]:
    print(f'===== {n}')
    R = C / 'lessons/renders' / n
    files = sorted(f for f in R.rglob('*') if f.is_file())
    print(f'-- item 2: {len(files)} shipped files in lessons/renders/{n}')
    for f in files:
        rel = f.relative_to(C).as_posix()
        if f.stat().st_size == 0: print(f'EMPTY {rel}')
        if FORBIDDEN.search(f.name): print(f'FORBIDDEN {rel}')
    for f in files + sorted(x for d in C.glob(f'originals/fixit/{n}?-*') for x in d.rglob('*') if x.is_file()):
        a = account_hit(f.read_bytes(), USER)
        if a: print(f'ACCOUNT {f.relative_to(C).as_posix()}: {a!r}')
        for i, line in enumerate((text(f) or '').splitlines(), 1):
            if P2.search(line): print(f'HIT {f.relative_to(C).as_posix()}:{i}: {line.strip()[:220]}')
    for f in sorted(list((B / n / 'renders').rglob('*.out')) + list((B / n / 'sim').rglob('*.out'))):
        for i, line in enumerate((text(f) or '').splitlines(), 1):
            if 'forced disabled' in line or 'Loader Message' in line: print(f'LOADER {f.as_posix()}:{i}: {line.strip()[:200]}')
            if TF.search(line): print(f'BOOL {f.as_posix()}:{i}: {line.strip()[:200]}')
    page = next(C.glob(f'lessons/{n}-*.html'))
    print(f'-- item 3: {page.name}')
    for i, line in enumerate(page_text(page).splitlines(), 1):
        for m in sorted([*P3.finditer(line), *EXTRA.finditer(line)], key=lambda m: m.start()):
            print(f'PAGE {page.name}:{i}: [{m.group(0)}] {line[max(0, m.start() - 90):m.end() + 90].strip()}')
