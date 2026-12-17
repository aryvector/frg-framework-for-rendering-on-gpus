"""Lesson 113's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 100, 'l113-route')
    boxes = [(150, ['Steps 1 to 7', 'the rules, measured;', 'what a test must catch'], 'purple'), (70, ['Step 8', 'your file'], 'grey'),
             (100, ['Step 9', 'each rule'], 'blue'), (100, ['Step 10', 'each edge'], 'blue'),
             (100, ['Step 11', 'the layer'], 'green'), (100, ['Step 12', 'a run'], 'green'), (70, ['Step 13', 'judge'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 50, x - 1, 50)
        s.box(x, 18, w, 64, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def rule():
    """Step 1: from one sentence of the specification to two tests."""
    s = Svg(760, 250, 'l113-rule')
    s.text(20, 18, 'one valid usage rule of vkCmdCopyQueryPoolResults', 12, INK, bold=True)
    s.box(20, 28, 720, 40, ['VUID-vkCmdCopyQueryPoolResults-firstQuery-09437: "The sum of firstQuery and queryCount must be',
                            'less than or equal to the number of queries in queryPool"'], 'grey', 11)
    s.arrow(200, 70, 200, 98)
    s.arrow(560, 70, 560, 98)
    s.box(20, 100, 350, 70, ['a negative test: broken, and only that', 'firstQuery 1, queryCount 4, pool of 4: 5 > 4',
                             'one problem, ending "(VUID-...-09437)"'], 'red', 11, bold_first=True)
    s.box(390, 100, 350, 70, ['a positive test: at the edge, allowed', 'firstQuery 2, queryCount 2, pool of 4: 4 = 4',
                              'no problem'], 'green', 11, bold_first=True)
    s.text(20, 198, 'The negative test finds a rule left out, or named wrongly; the positive test finds a rule kept too strictly', 12,
           INK)
    s.text(20, 216, '(> written as >=). Neither finds what the other does: a rule needs both.', 12, INK)
    s.text(20, 240, 'Everything else in each case keeps every rule, so that one rule is all that can be reported.', 12, INK, bold=True)
    return s.html()


def layout():
    """Step 5: where a copy's results go, 64-bit with availability, offset 8, stride 24."""
    s = Svg(760, 210, 'l113-layout')
    s.text(20, 14, 'dstOffset 8, stride 24, 64-bit values with availability: 16 bytes a query', 12, INK, bold=True)
    scale = 5.2
    x0 = 30
    s.rect(x0, 34, 128 * scale, 40, 'grey')
    for q in range(4):
        at = 8 + 24 * q
        s.rect(x0 + at * scale, 34, 8 * scale, 40, 'blue')
        s.rect(x0 + (at + 8) * scale, 34, 8 * scale, 40, 'green')
        s.text(x0 + (at + 8) * scale, 30, f'query {q}', 11, INK, 'middle')
    for b in (0, 8, 32, 56, 80, 96, 128):
        s.text(x0 + b * scale, 92, str(b), 11, SOFT, 'middle')
    s.text(20, 124, 'blue: a timestamp; green: its availability, 1; grey: bytes the copy leaves as they were.', 12, INK)
    s.text(20, 146, 'Query i starts at dstOffset + i * stride. The last one needs its own 16 bytes, not a whole stride:', 12, INK)
    s.text(20, 164, 'the copy ends at 8 + 3 * 24 + 16 = 96. Bytes 96 to 103 would be the gap before a fifth query, and there is none.',
           12, INK)
    s.text(20, 194, 'Measured in Step 5: every byte outside the blue and green was 0xAB after the copy, as before it.', 12, INK, bold=True)
    return s.html()


def line():
    """Step 4: where the specification and the layer put the storage rule's line."""
    s = Svg(760, 248, 'l113-line')
    s.text(20, 18, 'the storage rule, 00824, for the copy every case starts from', 12, INK, bold=True)
    scale = 5.2
    x0 = 30
    s.rect(x0, 34, 8 * scale, 30, 'grey')
    s.rect(x0 + 8 * scale, 34, 88 * scale, 30, 'green')
    s.text(x0 + 8 * scale + 6, 54, 'the copy, from byte 8 to the end of the last result, 96', 11, INK)
    s.rect(x0 + 96 * scale, 34, 8 * scale, 30, 'red')
    for b in (0, 8, 96, 104):
        s.text(x0 + b * scale, 84, str(b), 11, SOFT, 'middle')
    s.text(x0 + 104 * scale + 8, 54, 'the layer\'s 8 bytes more', 11, INK)
    s.text(20, 112, 'a buffer of 96 to 103 bytes: big enough by the words, as the course reads them; the layer reports 00824,', 12, INK)
    s.text(20, 130, '"storage required (104) equal to dstOffset + (queryCount * stride)": a whole stride for the last query too,', 12, INK)
    s.text(20, 148, 'where its result takes 16 bytes. 24 in place of 16: the layer asks for 8 bytes more.', 12, INK)
    s.text(20, 178, 'one query, stride 0, from byte 8: its 16 bytes end at 24. Buffers of 16 and of 23 bytes are too small for it;', 12,
           INK)
    s.text(20, 196, 'the layer, counting 8 + 1 * 0 = 8, said nothing for either.', 12, INK)
    s.text(20, 228, 'So the layer is a second reading of the rules, not the rules: here it is stricter in one place and looser in another.',
           12, INK, bold=True)
    return s.html()


def watches():
    """Step 11: one broken case, two watches, in order."""
    s = Svg(760, 236, 'l113-watches')
    s.text(20, 18, 'one broken case, for example "a buffer of 95 bytes", in one command buffer, never submitted', 12, INK, bold=True)
    s.box(20, 32, 340, 74, ['1. RecordQueryCopy, given the broken copy', 'must fail: QueryCopy refuses the copy',
                            'watch 1: 0 new errors (nothing was recorded)'], 'red', 11, bold_first=True)
    s.arrow(362, 69, 398, 69)
    s.box(400, 32, 340, 74, ['2. vkCmdCopyQueryPoolResults, the same copy', 'recorded on purpose, so the layer sees it',
                             'watch 2: exactly 1 new error'], 'blue', 11, bold_first=True)
    s.arrow(570, 108, 570, 132)
    s.box(400, 134, 340, 58, ['3. the layer\'s error names the same rule', 'that QueryCopyProblems named, at its link\'s end'],
          'green', 11, bold_first=True)
    s.text(20, 150, 'Box 1 fails on a check that records what it refuses;', 12, INK)
    s.text(20, 168, 'box 3 fails on a check that names a rule the layer does not.', 12, INK)
    s.text(20, 220, 'Then the command buffer is ended and freed, and the next case gets a new one.', 12, INK, bold=True)
    return s.html()


FAILS = {  # from renders/matrix.out: bug -> the tests (0 to 3) that fail on it
    '01': {0, 2}, '02': {1}, '03': {0, 1, 2}, '04': {0, 1, 2, 3}, '05': {0, 1, 2}, '06': {1}, '07': {0, 2}, '08': {2},
    '09': {3}, '10': {1}, '11': {1}, '12': {1}, '13': {0, 2}, '14': {3}, '15': {3}}

BUGS = {  # judge.txt's bug lines, a few words each
    '01': '64-bit values aligned to 4', '02': 'the end as whole strides', '03': 'no bytes for availability',
    '04': "the pool's last query refused", '05': '00819 named for 00824', '06': 'a stride asked of one query',
    '07': "the buffer's usage not checked", '08': 'records before it checks', '09': 'records without 64-bit',
    '10': 'the end wraps round', '11': 'availability counted always', '12': 'PARTIAL refused on any pool',
    '13': "a 32-bit stride not checked", '14': 'records from query 0', '15': "records to the pool's last"}


def matrix():
    """Step 7: which of the four tests fails on which bug (renders/matrix.out)."""
    rows = list(FAILS)
    s = Svg(760, 92 + 24 * len(rows), 'l113-matrix')
    tests = [['Step 9', 'each rule alone'], ['Step 10', 'each edge'], ['Step 11', 'the layer'], ['Step 12', 'a run']]
    s.text(20, 40, 'the planted bug', 12, INK, bold=True)
    for k, (step, what) in enumerate(tests):
        s.text(330 + k * 110, 22, step, 12, INK, 'middle', bold=True)
        s.text(330 + k * 110, 40, what, 11, INK, 'middle')
    for r, bug in enumerate(rows):
        y = 50 + r * 24
        s.text(20, y + 15, f'{bug}  {BUGS[bug]}', 11, INK)
        for k in range(len(tests)):
            caught = k in FAILS[bug]
            s.box(330 + k * 110 - 48, y + 1, 96, 20, ['fails' if caught else 'passes'], 'red' if caught else 'grey', 10)
    s.text(20, 78 + 24 * len(rows), 'a red cell: the test fails on that bug, so catches it. Every row has at least one.', 12, INK)
    return s.html()
