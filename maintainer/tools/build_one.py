#!/usr/bin/env python3
"""build_one.py NN: Windows port of build_one.sh. Builds one lesson page and runs the checks that only read, safe beside
other agents' builds. (The site-wide writers, navigation, terms and the search index, are run by the coordinator at the
end.) Markdown 3.10 comes from the toolchain venv (maintainer/env.sh). Exit 1 if the page did not build."""
import os, re, subprocess, sys
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

# no __pycache__ from lesson.py's import of lessons/NN/diagrams.py, nor in the course's tools/ (6 December)
os.environ['PYTHONDONTWRITEBYTECODE'] = '1'; sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from wintools import Lock

N = sys.argv[1]
C, K, L = Path(COURSE_DIR), Path(f'{REF_DIR}/lessonkit'), Path(f'{REF_DIR}/lessons/{N}')
py = sys.executable


def out(cmd, **kw):
    r = subprocess.run(cmd, capture_output=True, text=True, **kw)
    return r.stdout + r.stderr


with Lock(f'{SCRATCH_DIR}/page-build.lock'):
    if subprocess.run([py, str(K / 'lesson.py'), str(L), str(C)]).returncode: sys.exit(1)
    # lesson.py leaves an empty bottom-nav; refill it (9 Dec: it stayed empty until the end checks). Writes only the
    # pages whose links differ, so normally just this one.
    nav = out([py, 'tools/navigation.py', '--write'], cwd=C)
    if 'rewritten on' not in nav: sys.exit('navigation.py failed:\n' + nav)
    print(nav.rstrip().splitlines()[0].strip())
print(out([py, 'tools/check_diagrams.py'], cwd=C).rstrip().splitlines()[-1])
print(out([py, 'tools/check_prose.py'], cwd=C).rstrip().splitlines()[-1])
page = next((C / 'lessons').glob(f'{N}-*.html'))
print('\n'.join(l for l in out([py, 'tools/check_api_names.py'], cwd=C).splitlines() if page.name in l or 'flagged' in l))
print(out([py, str(K / 'check_sigs.py'), str(C), str(L)]).rstrip())
# The list goes to a file (12 Dec): printed, its ~90 lines stayed in an agent's context for every later call.
links = out([py, 'tools/term_links.py', f'lessons/{page.name}'], cwd=C).splitlines()[1:]
listing = Path(f'{SCRATCH_DIR}/termlinks/{N}.txt')
listing.parent.mkdir(parents=True, exist_ok=True)
listing.write_text('\n'.join(links) + '\n', encoding='utf-8')
print(f'term links on lessons/{page.name}: {len(links)}, listed in {SCRATCH_DIR}/termlinks/{N}.txt '
      '(read it once after your last prose change: check each is used in the term\'s sense)')
