# Lesson 52: the page blocks that are not run as traces. Read by frgtools/traces.py 52.
# No VARIANTS: the wrong versions this page describes are the course's planted bugs (testing/52-ask-before-you-test/
# planted/01.cpp to 07.cpp), which traces.cpp compiles as they are, beside the correct subject, and calls from CHECK
# lines (see its header). What a wrong test does is measured by the judge itself: renders/judged.py and judged.out.

NOT_CODE = {
    'FRG_TEST("Demo: what CHECK, CHECK_MESSAGE and REQUIRE_MESSAGE print",':
        'a test, which runs only inside the test program: renders/judged.py adds it to the shipped MyTests.cpp '
        '(renders/demo-MyTests.cpp) and runs JudgeTests.bat 52; its output is renders/judged.out, "demo"',
    'JudgeTests.bat 52': 'a command for the terminal',
}

VARIANTS = []
COMPILES = []
