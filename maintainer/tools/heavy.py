#!/usr/bin/env python3
"""heavy.py [--alone] CMD...: Windows port of heavy.sh. Runs CMD in one of five heavy-run slots (this machine has 12 logical CPUs, batch work
limited to 8 by lowprio.py; six agents at once, learner 15 Dec), and prints CMD's output; exit code CMD's. --alone takes every slot: for anything whose output quotes
a time. reftest.py takes its own lock (one shared folder). Run from Git Bash after `source maintainer/env.sh`."""
import os, subprocess, sys, time
from pathlib import Path
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

# no __pycache__ beside the scripts it runs (49 were found in the bundle's lessons/, 6 December)
os.environ['PYTHONDONTWRITEBYTECODE'] = '1'; sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
from wintools import Lock
from hiddendesk import run_hidden

SLOTS = [Path(f'{SCRATCH_DIR}/heavy{i}.lock') for i in range(5)]
args = sys.argv[1:]
alone = args[:1] == ['--alone']
if alone: args = args[1:]
if not args: raise SystemExit(__doc__)

if alone:
    held = [Lock(p).__enter__() for p in SLOTS]
else:
    held = None
    while not held:
        for p in SLOTS:
            lock = Lock(p)
            if lock.try_acquire(): held = [lock]; break
        else: time.sleep(3)
try:
    code = run_hidden(args)   # on a hidden desktop: a --window run never shows on the screen (12 Dec)
finally:
    for lock in held: lock.__exit__()
sys.exit(code)
