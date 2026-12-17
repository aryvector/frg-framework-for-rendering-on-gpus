# Lesson 121: the page blocks that are not run. Read by frgtools/traces.py 121. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'shader        what            where              declared as':
        "a table of what the four shaders renders/measure121.cpp compiles (Step 2's program) declare, read from them; "
        "the program's run is renders/make.out",
    'RunApps.bat 121': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = []
