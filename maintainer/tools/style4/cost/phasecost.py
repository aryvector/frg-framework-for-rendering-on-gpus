"""phasecost.py [--by-lesson] [--lesson NN] RUN...: token usage of workflow runs, per phase (first word of each agent's label: write,
review, fix, ...) or, with --by-lesson, per lesson (second word). RUN is a run id (wf_...) of any session of this project.
--lesson NN counts only that lesson's agents (per phase). Prints agents, wall minutes, tool calls, tokens (input, cache write, cache read, output) and models; then the total.
Cache read is the bulk of the cost: compare runs on it (style4/OPTIMIZE-LOG.md)."""
import json, sys
from collections import defaultdict
from datetime import datetime
from pathlib import Path

import os
PROJECT = Path(os.environ.get('FRG_TRANSCRIPTS') or sys.exit('set FRG_TRANSCRIPTS to the folder of the agent transcripts of this repo (maintainer/README.md, "Costs")'))
K = ('input_tokens', 'cache_creation_input_tokens', 'cache_read_input_tokens', 'output_tokens')
NAME = {'input_tokens': 'input', 'cache_creation_input_tokens': 'cwrite', 'cache_read_input_tokens': 'cache',
        'output_tokens': 'output'}


def run_dir(run):
    found = list(PROJECT.glob(f'*/subagents/workflows/{run}'))
    if not found: sys.exit(f'no workflow run {run} under {PROJECT}')
    return found[0]


def main(argv):
    by_lesson = '--by-lesson' in argv
    only = argv[argv.index('--lesson') + 1] if '--lesson' in argv else None
    runs = [a for a in argv if not a.startswith('--') and a != only]
    if not runs: sys.exit(__doc__)
    agg = defaultdict(lambda: {'n': 0, 'min': 0.0, 'tools': 0, 'models': set(), **{k: 0 for k in K}})
    for run in runs:
        for meta in run_dir(run).glob('agent-*.meta.json'):
            words = json.loads(meta.read_text(encoding='utf-8')).get('description', '?').split()
            if only and (len(words) < 2 or words[1] != only): continue
            key = (words[1] if len(words) > 1 else '?') if by_lesson else (words[0] if words else '?')
            a = agg[key]; a['n'] += 1
            ts, seen = [], set()
            for line in meta.with_name(meta.name.replace('.meta.json', '.jsonl')).read_text(encoding='utf-8').splitlines():
                try:
                    e = json.loads(line)
                except ValueError:
                    continue
                if e.get('timestamp'):
                    ts.append(datetime.fromisoformat(e['timestamp'].replace('Z', '+00:00')))
                m = e.get('message') or {}
                if e.get('type') != 'assistant' or not isinstance(m, dict): continue
                if m.get('model'): a['models'].add(m['model'])
                a['tools'] += sum(1 for c in m.get('content') or [] if isinstance(c, dict) and c.get('type') == 'tool_use')
                if m.get('id') in seen: continue   # one API message can be split over several lines: count it once
                seen.add(m.get('id'))
                for k in K: a[k] += (m.get('usage') or {}).get(k, 0) or 0
            if ts: a['min'] += (max(ts) - min(ts)).total_seconds() / 60
    tot = {k: 0 for k in K}
    for key, a in sorted(agg.items(), key=lambda x: -x[1]['cache_read_input_tokens']):
        print(f"{key}\tagents {a['n']}\t{a['min']:.0f} min\ttools {a['tools']}\t" +
              '\t'.join(f"{NAME[k]} {a[k] / 1e6:.2f}M" for k in K) + '\t' + ','.join(sorted(a['models'])))
        for k in K: tot[k] += a[k]
    print('TOTAL\t' + '\t'.join(f"{NAME[k]} {tot[k] / 1e6:.2f}M" for k in K))


if __name__ == '__main__':
    main(sys.argv[1:])
