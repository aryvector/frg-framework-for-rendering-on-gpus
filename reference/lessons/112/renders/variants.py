# Lesson 112: the page blocks that are not run. Read by frgtools/traces.py 112. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'RunApps.bat 112': 'a command for the course folder; its output is sim/final.txt',
    'Apps\\112a\\Build\\app.exe --frames 3': 'a command for the course folder; what it gave is renders/byhand.out',
}

VARIANTS = []

COMPILES = []
