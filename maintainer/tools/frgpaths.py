"""The repo's folders, found from this file's own place (maintainer/tools/frgpaths.py), so no tool names a fixed path.

    from frgpaths import REPO_DIR, COURSE_DIR, REF_DIR, TOOLS_DIR, BRIEFS_DIR, SCRATCH_DIR, REPORTS_DIR

maintainer/env.sh puts maintainer/tools on PYTHONPATH, so every maintainer script can import this. All values are
strings with forward slashes ('C:/.../course'), the form the tools always used. Scratch and reports live under work/,
which git ignores. FRG_SCRATCH overrides the scratch folder (a run that must not touch work/scratch).

C++ programs get the same root as the define FRGP_REPO (a string literal), from the tool that compiles them
(traces.py, and the make.py of a lesson whose program reads files), and include course files as "course/...".
"""
import os
from pathlib import Path

REPO_DIR = Path(__file__).resolve().parent.parent.parent.as_posix()
COURSE_DIR = REPO_DIR + '/course'
REF_DIR = REPO_DIR + '/reference'
TOOLS_DIR = REPO_DIR + '/maintainer/tools'
BRIEFS_DIR = REPO_DIR + '/maintainer/briefs'
SCRATCH_DIR = (os.environ.get('FRG_SCRATCH') or REPO_DIR + '/work/scratch').replace('\\', '/').rstrip('/')
REPORTS_DIR = REPO_DIR + '/work/reports'


def cxx_define(gnu=False):
    """The compiler flag that gives a C++ program the repo root as FRGP_REPO."""
    return ('-D' if gnu else '/D') + f'FRGP_REPO="{REPO_DIR}"'


if __name__ == '__main__':
    assert Path(REPO_DIR, 'maintainer', 'tools', 'frgpaths.py').is_file(), REPO_DIR
    assert Path(COURSE_DIR).is_dir() and Path(REF_DIR).is_dir(), 'course/ or reference/ missing beside maintainer/'
    for k in ('REPO_DIR', 'COURSE_DIR', 'REF_DIR', 'TOOLS_DIR', 'BRIEFS_DIR', 'SCRATCH_DIR', 'REPORTS_DIR'):
        print(f'{k:12} {globals()[k]}')
