#!/usr/bin/env python3
"""Prints the first four columns of the page's Step 6 table from appvariants.out: each run, its lesson, the mistake
(the patch's first line) and where RunApps stops, with how many picture checks pass. The fifth column, what each run
shows, was written by hand from the measured lines of appvariants.out.   python3 table.py appvariants.out"""
import re, sys

text = open(sys.argv[1] if len(sys.argv) > 1 else 'appvariants.out').read()
runs = {}
for block in text.split('==== ')[1:]:
    name = block.split('\n', 1)[0].strip()
    m = re.search(r'^Mistake: (.*)$', block, re.M); mistake = m.group(1) if m else ''
    m = re.search(r'^Topic: Lesson (\d+)$', block, re.M); topic = m.group(1) if m else ''
    ok = re.search(r'^exit: 0$', block, re.M) is not None
    count = re.findall(r'(\d+) of (\d+) passing', block)
    if '[5/5]' in block:
        where = ('passes, %s of %s' if ok else 'stage 5, %s of %s') % count[-1]
    elif '[4/5]' in block:
        where = 'stage 4'
        m = re.search(r'exit code (\d+)', block)
        if m and m.group(1) != '1': where += ', exit code ' + m.group(1)
    elif '[3/5]' in block:
        where = 'stage 3'
    else:
        where = 'stage 2'
    runs[name] = (topic, mistake, where)

if __name__ == '__main__':
    for name, (topic, mistake, where) in runs.items():
        print(f'{name} | {topic} | {mistake} | {where}')
