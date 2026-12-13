# Lesson 72: the page blocks that are not run as traces. Read by frgtools/traces.py 72.
# No VARIANTS: the wrong versions this page describes are the course's planted bugs (testing/72-stress-and-hazards/
# planted/01.cpp to 11.cpp), which traces.cpp compiles as they are, each in a namespace of its own, beside the correct
# subject, and calls from CHECK lines (see its header). What a wrong test does is measured by the judge itself:
# renders/matrix.py (matrix.out, matrix-kept/) and narrow.py (narrow.out).

NOT_CODE = {
    'FRG_TEST("title", "why", "hint")':
        'the frame of a GPU test (Lesson 52, Step 7), with a comment in place of the work: it runs only inside the '
        'test program, and every test of the answer (answer/MyTests.cpp, judged in sim/) has it',
    'JudgeTests.bat 72': 'a command for the terminal',
}

VARIANTS = []

DOCTEST = '#include "C:/home/you/gpud-course/frg/third_party/doctest.h"\n'
COMPILES = [
    # Step 8's reminder: doctest refuses a && inside CHECK_MESSAGE; in parentheses it compiles
    ('and_refused', DOCTEST + 'void f(bool a, bool b) { CHECK_MESSAGE(a && b, "both"); }\n', 'error',
     "error C2338: static assertion failed: 'Expression Too Complex Please Rewrite As Binary Comparison!'"),
    ('and_in_parentheses', DOCTEST + 'void f(bool a, bool b) { CHECK_MESSAGE((a && b), "both"); }\n', 'ok', ''),
]
