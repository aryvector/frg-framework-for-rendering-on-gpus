"""needs.py RUN: every agent of workflow run RUN that returned blocked or failed, or died (null): its label, needs and
disputed lines. What the coordinator must decide (COORDINATOR-RUNBOOK.md, "A lesson comes back blocked")."""
import json, sys
from pathlib import Path

import os
PROJECT = Path(os.environ.get('FRG_TRANSCRIPTS') or sys.exit('set FRG_TRANSCRIPTS to the folder of the agent transcripts of this repo (maintainer/README.md, "Costs")'))
if len(sys.argv) != 2: sys.exit(__doc__)
found = list(PROJECT.glob(f'*/subagents/workflows/{sys.argv[1]}'))
if not found: sys.exit(f'no workflow run {sys.argv[1]}')
d = found[0]
label = {}
for meta in d.glob('agent-*.meta.json'):
    label[meta.name[len('agent-'):-len('.meta.json')]] = json.loads(meta.read_text(encoding='utf-8')).get('description', '?')
for line in open(d / 'journal.jsonl', encoding='utf-8'):
    e = json.loads(line)
    if e.get('type') != 'result': continue
    r = e.get('result')
    who = f"{label.get(e.get('agentId'), '?')} (transcript {d / ('agent-' + str(e.get('agentId')) + '.jsonl')})"
    if r is None: print('== DIED:', who); continue
    if isinstance(r, dict) and r.get('status') in ('blocked', 'failed'):
        print(f"== {r['status'].upper()}: {who}")
        for k in ('needs', 'disputed'):
            for x in r.get(k) or []: print(f'[{k}]', x)
