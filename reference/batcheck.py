# Block-depth check for cmd batch files: REM lines ignored, ^( and ^) ignored,
# quoted strings ignored. Depth must never go negative and must end at zero.
import re, sys
from pathlib import Path
bad = 0
for f in sorted(Path('.').rglob('*.bat')):
    depth, problems = 0, []
    for n, line in enumerate(f.read_text().splitlines(), 1):
        s = line.strip()
        if re.match(r'(?i)^(rem\b|::)', s) or s.startswith('@rem'): continue
        s = s.replace('^(', '').replace('^)', '')
        s = re.sub(r'"[^"]*"', '""', s)
        for ch in s:
            if ch == '(': depth += 1
            elif ch == ')':
                depth -= 1
                if depth < 0: problems.append(f'line {n}: closes a block that is not open'); depth = 0
    if depth != 0: problems.append(f'{depth} block(s) never closed')
    if problems: bad += 1; print(f'  {str(f):26} ' + '; '.join(problems[:2]))
print(f'  batch files checked: {len(list(Path(".").rglob("*.bat")))}, nesting problems: {bad}')
sys.exit(1 if bad else 0)
