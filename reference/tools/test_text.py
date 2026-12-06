#!/usr/bin/env python3
"""Replaces one of a FRG_TEST's text arguments (its why or its hint), matched by its joined text.
    python3 test_text.py TESTFILE "old text, joined" "new text"
The new text is re-wrapped into string literals of about 70 characters, as the test files write them."""
import re, sys
p, old, new = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(p).read()
hit = None
for mm in re.finditer(r'FRG_TEST\(\s*"((?:[^"\\]|\\.)*)",\s*((?:"(?:[^"\\]|\\.)*"\s*)+),\s*((?:"(?:[^"\\]|\\.)*"\s*)+)\)', s):
    for g in (2, 3):
        if ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', mm.group(g))) == old: hit = (mm, g)
if not hit: sys.exit(f'not found: {old[:60]}')
mm, g = hit
lines, cur = [], ''
for w in new.split(' '):
    if cur and len(cur) + len(w) + 1 > 70: lines.append(cur + ' '); cur = w
    else: cur = (cur + ' ' + w) if cur else w
lines.append(cur)
lit = '\n         '.join('"' + l.replace('"', '\\"') + '"' for l in lines)
s = s[:mm.start(g)] + lit + s[mm.end(g):]
open(p, 'w').write(s)
print('  replaced')
