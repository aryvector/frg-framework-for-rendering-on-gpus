"""coordcost.py FROM TO: the coordinator's own usage (the main chat sessions of this project, not their agents) between
two local ISO times, e.g. coordcost.py 2026-12-13T12:30 2026-12-13T18:00. Prints API calls, tool calls, tokens, and
the average cache read a call (how big the coordinator's context has grown)."""
import json, sys
from datetime import datetime, timezone
from pathlib import Path

import os
PROJECT = Path(os.environ.get('FRG_TRANSCRIPTS') or sys.exit('set FRG_TRANSCRIPTS to the folder of the agent transcripts of this repo (maintainer/README.md, "Costs")'))
K = ('input_tokens', 'cache_creation_input_tokens', 'cache_read_input_tokens', 'output_tokens')
if len(sys.argv) != 3: sys.exit(__doc__)
lo, hi = (datetime.fromisoformat(t).astimezone(timezone.utc) for t in sys.argv[1:3])
s, seen, tools, msgs, models = {k: 0 for k in K}, set(), 0, 0, set()
for f in PROJECT.glob('*.jsonl'):   # one file per main session; agents' transcripts sit in subfolders
    for line in open(f, encoding='utf-8'):
        try: e = json.loads(line)
        except ValueError: continue
        t, m = e.get('timestamp'), e.get('message')
        if not t or e.get('type') != 'assistant' or not isinstance(m, dict): continue
        if not lo <= datetime.fromisoformat(t.replace('Z', '+00:00')) <= hi: continue
        tools += sum(1 for c in m.get('content') or [] if isinstance(c, dict) and c.get('type') == 'tool_use')
        if m.get('id') in seen: continue
        seen.add(m.get('id')); msgs += 1; models.add(m.get('model'))
        for k in K: s[k] += (m.get('usage') or {}).get(k, 0) or 0
per = s['cache_read_input_tokens'] / msgs / 1e3 if msgs else 0
print(msgs, 'API calls', tools, 'tool calls', {k: f'{v / 1e6:.2f}M' for k, v in s.items()}, sorted(filter(None, models)),
      f'~{per:.0f}k cache read a call')
