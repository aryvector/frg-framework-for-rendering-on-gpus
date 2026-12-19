"""clear_scratch.py END [--do]: after a batch's tag is pushed, move finished-work scratch in work/scratch into
trash/clean-<END>/; then empty the trash (scratchpad empty_trash.py, or delete trash/clean-<END>).
Kept: *.lock, the tool caches (traces, refapp-cache-win, reftest_build, fastref), endcheck's self-test inputs (end5,
prep), trash, and of END (this batch's end-check folder, e.g. end8) only its *.md files and course/windows-report.txt:
the next batch's --ref-report. Learner rule (8 December): a clean workspace after every batch.
--keep AA-BB keeps style4w-NN for those lessons: the next batch's porters ran ahead (learner 14 December).
Without --do it only prints."""
import shutil, sys
from pathlib import Path
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
T = Path(SCRATCH_DIR)
if len(sys.argv) < 2: raise SystemExit(__doc__)
end, do = sys.argv[1], '--do' in sys.argv
assert (T / end / 'course' / 'windows-report.txt').is_file(), f'{end}/course/windows-report.txt missing: wrong END?'
KEEP = {'trash', 'traces', 'refapp-cache-win', 'reftest_build', 'fastref', 'end5', 'prep', end}
if '--keep' in sys.argv:
    a, b = map(int, sys.argv[sys.argv.index('--keep') + 1].split('-'))
    KEEP |= {f'style4w-{n:02d}' for n in range(a, b + 1)}
dest = T / 'trash' / f'clean-{end}'
moved = 0


def move(p, sub=''):
    global moved
    moved += 1
    print('move', (sub + '/' if sub else '') + p.name)
    if do:
        (dest / sub).mkdir(parents=True, exist_ok=True)
        shutil.move(str(p), str(dest / sub / p.name))


for p in sorted(T.iterdir()):
    if p.name not in KEEP and p.suffix != '.lock':
        move(p)
for p in sorted((T / end).iterdir()):
    if p.suffix != '.md' and p.name != 'course':
        move(p, end)
for p in sorted((T / end / 'course').iterdir()):
    if p.name != 'windows-report.txt':
        move(p, end + '-course')
print('moved' if do else 'would move', moved)
