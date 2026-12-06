# Recover reference shaders from the build transcripts: the LAST heredoc that
# wrote each file, with shell variables expanded the way the shell did.
import json, re, sys
from pathlib import Path
T = sorted(Path('/mnt/transcripts').glob('2026-09-*.txt'))
want = set(sys.argv[1:])
found = {}
cmd_re = re.compile(r'^\s*"command": (".*"),?\s*$')
here = re.compile(r"cat > (\S+) << ('?)(\w+)\2\n(.*?)\n\3(?:\n|$)", re.S)
assign = re.compile(r"^(\w+)='([^']*)'\s*$", re.M)
for t in T:
    for line in t.read_text(errors='replace').splitlines():
        m = cmd_re.match(line)
        if not m: continue
        try: cmd = json.loads(m.group(1))
        except Exception: continue
        if 'sctest' not in cmd and 'cd /tmp' not in cmd: continue
        env = dict(assign.findall(cmd))
        for h in here.finditer(cmd):
            name = Path(h.group(1)).name
            if name not in want: continue
            body = h.group(4)
            if not h.group(2):   # unquoted heredoc: the shell expanded $VAR
                body = re.sub(r'\$(\w+)|\$\{(\w+)\}', lambda v: env.get(v.group(1) or v.group(2), v.group(0)), body)
            found[name] = (t.name, body)
for n in sorted(want):
    if n in found:
        src, body = found[n]
        Path('/tmp/sctest', n).write_text(body + '\n')
        left = re.findall(r'\$\w+', body)
        print(f"  {n:18} from {src[:30]}  {len(body.splitlines()):3} lines" + (f"  UNRESOLVED {left}" if left else ''))
    else:
        print(f"  {n:18} NOT FOUND")

# printf 'fmt' "$PC" > name   — the form Part 1's references were written in
pf = re.compile(r"printf '((?:[^']|'\"'\"')*)'((?: \"\$\w+\")*) > (\S+)")
for t in T:
    for line in t.read_text(errors='replace').splitlines():
        m = cmd_re.match(line)
        if not m: continue
        try: cmd = json.loads(m.group(1))
        except Exception: continue
        if 'sctest' not in cmd: continue
        env = dict(assign.findall(cmd))
        for p in pf.finditer(cmd):
            name = Path(p.group(3)).name
            if name not in want: continue
            fmt = p.group(1).replace("'\"'\"'", "'")
            args = [env.get(a, '') for a in re.findall(r'\$(\w+)', p.group(2))]
            body = fmt.replace('\\n', '\n').replace('%%', '\0')
            for a in args: body = body.replace('%s', a, 1)
            found[name] = (t.name, body.replace('\0', '%').rstrip('\n'))
for n in sorted(want):
    if n in found:
        src, body = found[n]
        Path('/tmp/sctest', n).write_text(body + '\n')
        print(f"  {n:18} from {src[:30]}  {len(body.splitlines()):3} lines")
    else:
        print(f"  {n:18} NOT FOUND")
