#!/usr/bin/env python3
"""Every check on the course's pages and READMEs, in one run; exit 0 only if all pass.

    python tools/check_pages.py

  check_prose.py      the house style      check_diagrams.py   text inside its frame, no collisions
  navigation.py       the reading order    make_site_index.py --check, make_reviews.py --check: generated files up to date
  check_api_names.py  every engine name a page or README mentions exists in the headers, and is public
  check_object_layer.py  every public function of the object layer is called by a test, and named on a page or commented
                         where declared (compiles every test file against the course headers with cl: a few minutes)
  check_layout.py     no page, script or document names the old flat layout (frg/include/frg, src/X.cpp)
  check_app_sources.py  no app README's or app page's code uses an FRG_ macro or includes a standard header
"""
import subprocess, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CHECKS = [('prose', 'check_prose.py'), ('diagrams', 'check_diagrams.py'), ('navigation', 'navigation.py'),
          ('site index', 'make_site_index.py', '--check'), ('reviews', 'make_reviews.py', '--check'),
          ('engine names', 'check_api_names.py'), ('object layer', 'check_object_layer.py'), ('layout', 'check_layout.py'),
          ('app sources', 'check_app_sources.py')]

fail = 0
for name, script, *args in CHECKS:
    r = subprocess.run([sys.executable, str(ROOT / 'tools' / script), *args], cwd=ROOT, capture_output=True, text=True,
                       encoding='utf-8', errors='replace')
    lines = (r.stdout + r.stderr).rstrip().splitlines()
    if r.returncode == 0:
        print(f"  ok      {name}: {lines[-1].strip() if lines else ''}")
    else:
        print(f"  FAILED  {name}")
        for l in lines[-15:]: print('          ' + l)
        fail = 1
sys.exit(fail)
