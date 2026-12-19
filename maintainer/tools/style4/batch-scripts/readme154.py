"""Root README.md: progress 141 -> 154, the whole course (19 Dec 2026, after batch 142-154). Run make_readme_art.py 154 first.
Each old text must occur exactly once; backup in work/scratch/readme-bak/."""
import shutil
from pathlib import Path
from frgpaths import REPO_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
p = Path(REPO_DIR + '/README.md')
bk = Path(f'{SCRATCH_DIR}/readme-bak'); bk.mkdir(parents=True, exist_ok=True)
shutil.copy2(p, bk / 'README.md.pre-154')
t = p.read_text(encoding='utf-8')
EDITS = [
    ('alt="141 of 154 lessons redone on Windows: Parts 1 to 5 complete, Part 6 at 8 of 21."',
     'alt="154 of 154 lessons redone on Windows: Parts 1 to 6 complete."'),
    ('git tag -l "lessons-*"            lessons-01-40  lessons-41-50  ...  lessons-122-131  lessons-132-141\n'
     'git cat-file tag lessons-132-141  the status of one batch',
     'git tag -l "lessons-*"            lessons-01-40  lessons-41-50  ...  lessons-132-141  lessons-142-154\n'
     'git cat-file tag lessons-142-154  the status of one batch'),
    ('Windows only. Lessons 01 to 141 were measured on one machine with these versions.',
     'Windows only. Every lesson was measured on one machine with these versions.'),
    ('Every run in Lessons 01 to 141 but 76 and 79', 'Every run in the course but Lessons 76 and 79'),
]
for old, new in EDITS:
    assert t.count(old) == 1, old[:60]
for old, new in EDITS:
    t = t.replace(old, new)
p.write_text(t, encoding='utf-8', newline='\n')
print('ok', len(EDITS))
