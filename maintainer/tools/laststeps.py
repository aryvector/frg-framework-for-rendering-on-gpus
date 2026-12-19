"""Where a cut-off agent stopped: its last N tool calls and texts, from its transcript (.jsonl).

    python3 laststeps.py TRANSCRIPT.jsonl [N]      (N defaults to 40)

For a writer that a usage limit stopped (6 Dec 2026): its successor reads this instead of the whole transcript.
Each line: index, kind, and the call's description/command (or the text), cut to 300 characters."""
import json, sys


def steps(path):
    out = []
    with open(path, encoding='utf-8', errors='replace') as f:
        for line in f:
            try:
                rec = json.loads(line)
            except ValueError:
                continue
            msg = rec.get('message') or {}
            if msg.get('role') != 'assistant' or not isinstance(msg.get('content'), list):
                continue
            for part in msg['content']:
                if part.get('type') == 'text' and part.get('text', '').strip():
                    out.append(('text', part['text'].strip()))
                elif part.get('type') == 'tool_use':
                    inp = part.get('input') or {}
                    what = inp.get('description') or inp.get('command') or inp.get('file_path') or json.dumps(inp)
                    if inp.get('description') and inp.get('command'):
                        what = f"{inp['description']}: {inp['command']}"
                    out.append((part.get('name', '?'), str(what)))
    return out


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    n = int(sys.argv[2]) if len(sys.argv) > 2 else 40
    all_steps = steps(sys.argv[1])
    print(f'{len(all_steps)} steps in all; the last {min(n, len(all_steps))}:')
    for i, (kind, what) in enumerate(all_steps[-n:], start=max(0, len(all_steps) - n)):
        print(f'{i:4} {kind:6} ' + ' '.join(what.split())[:300])


if __name__ == '__main__':
    main()
