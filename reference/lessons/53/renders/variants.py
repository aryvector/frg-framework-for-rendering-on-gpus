# Lesson 53: the page blocks that are not run as traces. Read by frgtools/traces.py 53.
# No VARIANTS: the wrong versions this page describes are the course's planted bugs (testing/53-checking-results/
# planted/01.cpp to 07.cpp), which traces.cpp compiles as they are, each in a namespace of its own, beside the correct
# subject, and calls from CHECK lines (see its header). What a wrong test does is measured by the judge itself:
# renders/judged.py and judged.out.

NOT_CODE = {
    'FRG_TEST("title", "why", "hint")':
        'the frame of a GPU test (Lesson 52, Step 7), with a comment in place of the work: it runs only inside the '
        'test program, and every test of the answer (answer/MyTests.cpp, judged in sim/) has it',
    'JudgeTests.bat 53': 'a command for the terminal',
}

VARIANTS = []
COMPILES = []
