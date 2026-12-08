# Lesson 62: the page blocks that are not run. Read by frgtools/traces.py 62. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of an app (renders/variants/*.patch, appvariants.out); the
# traces check the arithmetic the page quotes, and the byhand_ traces that of the By-hand answers.

NOT_CODE = {
    'RunApps.bat 62': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = []
