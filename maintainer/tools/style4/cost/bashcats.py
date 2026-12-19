"""Bash commands of one agent, grouped by the tool they run. Usage: bashcats.py AGENT.jsonl"""
import json, re, sys
from collections import Counter
c, seen = Counter(), set()
for line in open(sys.argv[1], encoding='utf-8'):
    try: e = json.loads(line)
    except ValueError: continue
    m = e.get('message') or {}
    if e.get('type') != 'assistant' or not isinstance(m, dict): continue
    for x in m.get('content') or []:
        if isinstance(x, dict) and x.get('type') == 'tool_use' and x['name'] == 'Bash' and x['id'] not in seen:
            seen.add(x['id'])
            cmd = re.sub(r'^source \S+;?\s*(&&\s*)?', '', x['input'].get('command', '').strip())
            cmd = re.sub(r'^cd \S+\s*(&&|;)\s*', '', cmd)
            m2 = re.search(r'([\w.-]+\.py)', cmd)
            c[m2.group(1) if m2 else cmd.split()[0] if cmd else '?'] += 1
for k, v in c.most_common(): print(v, k)
