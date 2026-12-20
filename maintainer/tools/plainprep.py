"""plainprep.py NN [NN ...]: get lessons ready for the plain-language editor (brief D, 20 December 2026).

Per lesson, before any edit:
  work/backups/plainD/NN.lesson.md      a copy of reference/lessons/NN/lesson.md (never overwritten)
  work/scratch/plainD/cand/NN.txt       longsent.py --list NN
  work/scratch/plainD/words/NN.txt      words.py of the built page: its "required" is the editor's limit
  work/scratch/plainD/leaks/NN.txt      leaks.py NN's last line (shader pages show given lines; the count must not change)
Prints one line per lesson: NN, candidates, required. Refuses a lesson whose page source already differs from git's
copy (an edit before the backup would make the backup wrong).
"""
import shutil
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from frgpaths import REPO_DIR, REF_DIR, COURSE_DIR, TOOLS_DIR  # noqa: E402

WORK = Path(REPO_DIR) / 'work'


def run(*cmd):
    return subprocess.run(cmd, capture_output=True, text=True, encoding='utf-8', cwd=REPO_DIR)


def main(argv):
    for d in ('backups/plainD', 'scratch/plainD/cand', 'scratch/plainD/words', 'scratch/plainD/leaks'):
        (WORK / d).mkdir(parents=True, exist_ok=True)
    for a in argv:
        nn = a.zfill(2)
        src = Path(REF_DIR) / 'lessons' / nn / 'lesson.md'
        if run('git', 'diff', '--quiet', '--', str(src)).returncode != 0:
            sys.exit(f'{nn}: lesson.md already differs from git; back it up by hand first')
        bak = WORK / 'backups/plainD' / f'{nn}.lesson.md'
        if not bak.exists():
            shutil.copy2(src, bak)
        cand = run(sys.executable, f'{TOOLS_DIR}/longsent.py', '--list', nn)
        if cand.returncode:
            sys.exit(f'{nn}: longsent.py failed\n{cand.stderr}')
        (WORK / 'scratch/plainD/cand' / f'{nn}.txt').write_text(cand.stdout, encoding='utf-8')
        page = next(Path(COURSE_DIR, 'lessons').glob(f'{nn}-*.html'))
        words = run(sys.executable, f'{TOOLS_DIR}/style4/words.py', str(page))
        line = words.stdout.strip().splitlines()[-1] if words.stdout.strip() else ''
        if 'required' not in line:
            sys.exit(f'{nn}: words.py gave no "required" line\n{words.stderr}')
        (WORK / 'scratch/plainD/words' / f'{nn}.txt').write_text(line + '\n', encoding='utf-8')
        leaks = run(sys.executable, f'{TOOLS_DIR}/style4/leaks.py', nn)   # shader pages show given lines: not 0
        (WORK / 'scratch/plainD/leaks' / f'{nn}.txt').write_text(leaks.stdout.strip().splitlines()[-1] + '\n',
                                                                 encoding='utf-8')
        n_cand = sum(1 for x in cand.stdout.splitlines() if x and not x.startswith('=='))
        print(nn, 'candidates', n_cand, line.split(': ', 1)[1].split(',')[0])


if __name__ == '__main__':
    main(sys.argv[1:])
