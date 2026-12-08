# Lesson 54: the page blocks that are not run as traces. Read by frgtools/traces.py 54.
# No VARIANTS: the wrong versions this page describes are the course's planted bugs (testing/54-sweeps-and-edge-cases/
# planted/01.cpp to 05.cpp), which traces.cpp compiles as they are, beside the correct subject, and calls from CHECK
# lines (see its header). What a wrong test does is measured by the judge itself: renders/perbug.py and perbug.out.

NOT_CODE = {
    'JudgeTests.bat 54': 'a command for the terminal',
}

VARIANTS = []
COMPILES = []
