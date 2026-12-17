# Lesson 113: the page blocks that are not run as traces. Read by frgtools/traces.py 113.
# No VARIANTS: the wrong versions this page describes are the course's planted bugs (testing/113-from-the-spec-to-a-test/
# planted/01.cpp to 15.cpp), which traces.cpp compiles as they are, beside the correct subject, and calls from CHECK
# lines (see its header). What a wrong test does is measured by the judge itself: renders/judged.py, matrix.out,
# matrix-kept/, matrix-lean.out, narrow.out, lean.out.

NOT_CODE = {
    'JudgeTests.bat 113': 'a command for the terminal; its output is sim/step-0.txt and sim/final.txt',
}

VARIANTS = []
COMPILES = []
