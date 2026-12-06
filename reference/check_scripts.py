#!/usr/bin/env python3
"""Every script the course gives you exists for both Windows and Linux.

A .bat without its .sh (or the reverse) fails validation, except the named pairs and
exceptions below — each with its reason. Also checks every .bat has Windows line endings
and every .sh is executable with a bash shebang.

    python3 tools/check_scripts.py      exit status 1 on any fault
"""
import os, re, sys
from collections import Counter
from pathlib import Path

PAIRS = {'VerifyWindows.bat': 'VerifyLinux.sh'}                 # same job, platform-named
WINDOWS_ONLY = {'FindCompiler.bat': 'locates Visual Studio; Linux compilers are on the PATH, and CheckSetup.sh confirms one'}
FOLDERS = ['.', 'frg', 'tools/course']

faults = []; pairs = 0
for folder in FOLDERS:
    for f in sorted(Path(folder).glob('*.bat')):
        if f.name in WINDOWS_ONLY: continue
        partner = f.with_name(PAIRS.get(f.name, f.stem + '.sh'))
        if partner.exists(): pairs += 1
        else: faults.append(f"{f} has no Linux partner ({partner.name})")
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
        rev = {v: k for k, v in PAIRS.items()}
        partner = f.with_name(rev.get(f.name, f.stem + '.bat'))
        if not partner.exists(): faults.append(f"{f} has no Windows partner ({partner.name})")
        if not os.access(f, os.X_OK): faults.append(f"{f} is not executable")
        if not f.read_text().startswith('#!/usr/bin/env bash'): faults.append(f"{f} does not start with #!/usr/bin/env bash")
print(f"  scripts: {pairs} Windows/Linux pairs, {len(WINDOWS_ONLY)} Windows-only by design; {len(faults)} faults")
for x in faults: print("    " + x)
sys.exit(1 if faults else 0)
