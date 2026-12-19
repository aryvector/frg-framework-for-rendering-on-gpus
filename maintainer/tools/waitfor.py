#!/usr/bin/env python3
"""waitfor.py FILE TEXT [SECONDS]: wait, in the foreground, until FILE exists and holds TEXT; at most SECONDS (default 540).

For a run that can take longer than one foreground command (10 minutes): start it in the background with its output
going to FILE and a last line that holds TEXT, for example
    (heavy.py python3 x.py > SCR/x.log 2>&1; echo "EXIT $?" >> SCR/x.log)
then call `python3 waitfor.py SCR/x.log "EXIT " 540` in the foreground, again and again in the same turn, until it
prints "done". Never end your turn to wait: a workflow agent's turn ending is its hand-back.
Prints "done" and the file's last 5 lines (exit 0), or "still running after N s" and its last 3 lines (exit 2)."""
import sys, time
from pathlib import Path

path, text = Path(sys.argv[1]), sys.argv[2]
limit = float(sys.argv[3]) if len(sys.argv) > 3 else 540.0


def tail(n):
    try:
        return '\n'.join(path.read_text(encoding='utf-8', errors='replace').splitlines()[-n:])
    except OSError:
        return '(no file yet)'


start = time.monotonic()
while True:
    try:
        if text in path.read_text(encoding='utf-8', errors='replace'):
            print('done'); print(tail(5)); sys.exit(0)
    except OSError:
        pass
    if time.monotonic() - start >= limit:
        print(f'still running after {int(limit)} s'); print(tail(3)); sys.exit(2)
    time.sleep(5)
