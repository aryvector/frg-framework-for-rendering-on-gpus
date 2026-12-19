"""Course docs: Lessons 01 to 141 -> all 154 (batch 142-154, the last one, 19 Dec). Each old text must occur exactly once."""
import shutil
from pathlib import Path
from frgpaths import REPO_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
C = Path(REPO_DIR + '/course')
BK = Path(f'{REPO_DIR}/work/backups/win7/docs-before-154'); BK.mkdir(parents=True, exist_ok=True)

ROW6_OLD = ("| 6 | **Lessons 142 to 154 in the fourth shape.** Lessons 01 to 29 were rewritten in it on 29 November, 30 to 40 on "
            "4 December, 41 to 50 on 7 December, 51 to 70 on 8 December, 71 to 75 on 13 December, 76 to 80 on 14 December, "
            "81 to 90 on 15 December, 91 to 101 on 16 December, 102 to 121 on 17 December, 122 to 141 on 18 December; 142 to "
            "154 keep the third edition's pages until each is converted. | Lessons 01 to 131 done; 132 on, a few lessons at a "
            "time, each batch started by the course owner |")
ROW6_NEW = ("| 6 | **Every lesson in the fourth shape.** Lessons 01 to 29 were rewritten in it on 29 November, 30 to 40 on "
            "4 December, 41 to 50 on 7 December, 51 to 70 on 8 December, 71 to 75 on 13 December, 76 to 80 on 14 December, "
            "81 to 90 on 15 December, 91 to 101 on 16 December, 102 to 121 on 17 December, 122 to 141 on 18 December, 142 to "
            "154 on 19 December. | Done: all 154 lessons (19 December) |")
ROW7_OLD = ("| Lessons 01 to 141 done and reviewed (3, 4, 7, 8, 13, 14, 15, 16, 17 and 18 December); 142 to 154 not started |")
ROW7_NEW = ("| Done: all 154 lessons redone and reviewed (3, 4, 7, 8, 13, 14, 15, 16, 17, 18 and 19 December) |")

EDITS = {
    'docs/TODO.md': [
        (ROW6_OLD, ROW6_NEW),
        (ROW7_OLD, ROW7_NEW),
        ('Lessons 01 to 141 show runs made there (76 and 79 on an AMD Radeon RX 9070 XT).\n'
         '  Lessons 142 to 154 are not redone yet: they quote runs made before the move.\n',
         'Every lesson shows runs made there (76 and 79 on an AMD Radeon RX 9070 XT).\n'),
        ('- **The fourth shape, Lessons 01 to 141** (', '- **The fourth shape, every lesson** ('),
        ('102 to 121 on 17 December, 122 to 141 on 18 December): an idea',
         '102 to 121 on 17 December, 122 to 141 on 18 December, 142 to 154 on 19 December): an idea'),
    ],
    'docs/NOTES.md': [
        ('In Lessons 01 to 141: from a step\'s opening lines (what it is for) and, in a build step, "The contract"; '
         'from Lesson 142 on: from "The job" and "The idea"',
         'From a step\'s opening lines (what it is for) and, in a build step, "The contract"'),
    ],
}
THIRD_START = "- **The third edition's shapes, Lessons 142 to 154**"
THIRD_END = "\n- **The engine's tests**"

for rel, pairs in EDITS.items():
    p = C / rel
    shutil.copy2(p, BK / p.name)
    t = p.read_text(encoding='utf-8')
    for old, new in pairs:
        assert t.count(old) == 1, (rel, old[:70], t.count(old))
    for old, new in pairs:
        t = t.replace(old, new)
    if rel == 'docs/TODO.md':
        # the third edition's shapes are gone from every page: drop that bullet whole
        assert t.count(THIRD_START) == 1 and t.count(THIRD_END) == 1
        a = t.index(THIRD_START); b = t.index(THIRD_END)
        assert a < b
        t = t[:a] + t[b + 1:]
    p.write_text(t, encoding='utf-8', newline='\n')
    print(rel, len(pairs), 'edits')
