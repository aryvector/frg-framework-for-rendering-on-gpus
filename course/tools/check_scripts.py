#!/usr/bin/env python3
"""Every script the course gives you is a Windows .bat that cmd can run to its end.

The course is Windows only since 3 December 2026: a .sh in these folders is a fault. Also checks every .bat has
Windows line endings, defines each label once, and has a target for every goto or call.

    python3 tools/check_scripts.py      exit status 1 on any fault
"""
import re, sys
from collections import Counter
from pathlib import Path

FOLDERS = ['.', 'frg', 'tools/course']

faults = []; scripts = 0
for folder in FOLDERS:
    for f in sorted(Path(folder).glob('*.bat')):
        scripts += 1
        if b'\n' in f.read_bytes().replace(b'\r\n', b''): faults.append(f"{f} has lines without Windows line endings")
        # labels: each defined once, and every goto or call :label has its target — a missing
        # label ends the script with an error only when that line is reached
        text = f.read_bytes().decode('utf-8', 'replace')
        defs = Counter(re.findall(r'^:([A-Za-z_][A-Za-z0-9_]*)\s*$', text, re.M))
        targets = set(re.findall(r'(?:goto|call)\s+:([A-Za-z_][A-Za-z0-9_]*)', text, re.I)) - {'eof', 'EOF'}
        for lab, n in defs.items():
            if n > 1: faults.append(f"{f}: label :{lab} defined {n} times")
        for lab in sorted(targets - set(defs)): faults.append(f"{f}: goto or call :{lab}, which is not defined")
    for f in sorted(Path(folder).glob('*.sh')):
        faults.append(f"{f}: the course is Windows only; a Linux script does not ship")
print(f"  scripts: {scripts} Windows scripts; {len(faults)} faults")
for x in faults: print("    " + x)
sys.exit(1 if faults else 0)
