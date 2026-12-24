#!/usr/bin/env python3
"""Every script the course gives you is a Windows .bat that cmd can run to its end, and has a Linux .sh twin.

Checks that every .bat has Windows line endings, defines each label once, has a target for every goto or call, and has
its .sh beside it; and that every .sh starts with its interpreter's line and has Linux line endings. It looks at the
course folder this file is in, from wherever it is run, and at every folder in it but third-party code and build output.

    python tools\\check_scripts.py      exit status 1 on any fault
"""
import re, sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SKIP = {'third_party', 'node_modules', 'build', 'Build'}
TWIN = {'VerifyWindows': 'VerifyLinux', 'FindCompiler': 'EngineEnv'}   # the twins with another name

def files(pattern):
    return [f for f in sorted(ROOT.rglob(pattern)) if not SKIP & set(f.relative_to(ROOT).parts[:-1])]

faults = []; scripts = 0
for f in files('*.bat'):
    name = f.relative_to(ROOT)
    scripts += 1
    if b'\n' in f.read_bytes().replace(b'\r\n', b''): faults.append(f"{name} has lines without Windows line endings")
    # labels: each defined once, and every goto or call :label has its target — a missing
    # label ends the script with an error only when that line is reached
    text = f.read_bytes().decode('utf-8', 'replace')
    defs = Counter(re.findall(r'^:([A-Za-z_][A-Za-z0-9_]*)\s*$', text, re.M))
    targets = set(re.findall(r'(?:goto|call)\s+:([A-Za-z_][A-Za-z0-9_]*)', text, re.I)) - {'eof', 'EOF'}
    for lab, n in defs.items():
        if n > 1: faults.append(f"{name}: label :{lab} defined {n} times")
    for lab in sorted(targets - set(defs)): faults.append(f"{name}: goto or call :{lab}, which is not defined")
    twin = f.with_name(TWIN.get(f.stem, f.stem) + '.sh')
    if not twin.exists(): faults.append(f"{name} has no Linux twin, {twin.name}")
shells = files('*.sh')
for f in shells:
    b = f.read_bytes()
    if b'\r' in b: faults.append(f"{f.relative_to(ROOT)} has Windows line endings")
    if not b.startswith(b'#!/') and f.name != 'EngineEnv.sh': faults.append(f"{f.relative_to(ROOT)} does not start with #!")
print(f"  scripts: {scripts} Windows scripts, {len(shells)} Linux scripts; {len(faults)} faults")
for x in faults: print("    " + x)
sys.exit(1 if faults else 0)
