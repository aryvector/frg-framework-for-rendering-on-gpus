"""Keeps the lesson titles TestEngine prints (frg/tests/TestMain.cpp, LessonTitle) equal to the syllabus.

    python tools/sync_test_titles.py          rewrite the table
    python tools/sync_test_titles.py --check  exit 1 if it is out of date

Only lessons that have a test file get an entry: a Test<N>*.cpp in frg/tests, or a testing lesson's folder,
testing/<N>-*/, whose MyTests.cpp the judge runs (JudgeTests). The table is generated because a hand-kept one drifted:
it named 6 of 43 tested lessons.
"""
import re, sys
from pathlib import Path
root = Path(__file__).resolve().parent.parent
syllabus = (root / 'docs' / 'SYLLABUS.md').read_text(encoding='utf-8')
titles = {int(n): t.strip() for n, t in re.findall(r'^\|\s*(\d+)\s*\|\s*([^|]+?)\s*\|\s*[A-Z]\s*\|', syllabus, re.M)}
tested = sorted({int(m.group(1)) for f in (root / 'frg' / 'tests').glob('Test*.cpp') if (m := re.match(r'Test(\d+)', f.name))} |
                {int(m.group(1)) for d in (root / 'testing').glob('*-*') if d.is_dir() and (m := re.match(r'(\d+)-', d.name))})
missing = [n for n in tested if n not in titles]
if missing: sys.exit(f"  lessons with tests but no syllabus title: {missing}")
body = ''.join(f'    if (suite == "L{n:02d}") return "{titles[n].replace(chr(34), chr(92) + chr(34))}";\n' for n in tested)
main = root / 'frg' / 'tests' / 'TestMain.cpp'
text = main.read_text(encoding='utf-8')
new = re.sub(r'(const char\* LessonTitle\(const std::string& suite\)\n\{\n).*?(    return "";\n\})',
             lambda m: m.group(1) + '    // Generated from docs/SYLLABUS.md by tools/sync_test_titles.py. Do not edit by hand.\n' + body + m.group(2), text, flags=re.S)
if '--check' in sys.argv:
    if new != text: sys.exit("  test titles: out of date with the syllabus (run tools/sync_test_titles.py)")
    print(f"  test titles: {len(tested)} lessons, up to date")
else:
    main.write_text(new, encoding='utf-8'); print(f"  test titles: {len(tested)} lessons written")
