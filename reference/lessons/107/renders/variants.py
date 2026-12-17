# Lesson 107: the page blocks that are not run. Read by frgtools/traces.py 107. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'RunApps.bat 107': 'a command for the course folder; its output is sim/final.txt',
    'Apps\\107a\\Build\\app.exe --frames 2': 'commands for the course folder; what each gave is renders/byhand.out',
}

VARIANTS = []

COMPILES = []
