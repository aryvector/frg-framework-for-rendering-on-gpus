# Lesson 58: the page blocks that are not run, and the wrong versions its further cases describe. Read by
# frgtools/traces.py 58. The lesson's answer is two apps, so its own mistakes are measured by appvariants.py, each a
# patch of the app (renders/variants/*.patch); the one wrong version here is Lesson 55's DispatchFor rounding down, a
# change to the reference engine, which the page's group count and reach (Steps 14 and 15) are checked against.

NOT_CODE = {
    'RunApps.bat 58': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = [
    # Steps 14 and 15: the groups rounded down (run a01 measures what App A then draws)
    ('dispatch_rounds_down', 'refimpl',
     'return b == 0u ? 0u : a / b + (a % b != 0u ? 1u : 0u); };',
     'return b == 0u ? 0u : a / b; };'),
]

COMPILES = []
