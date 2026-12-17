# Lesson 103: the page blocks that are not run. Read by frgtools/traces.py 103. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'RunApps.bat 103': 'a command for the course folder; its output is sim/final.txt',
    r'Apps\103a\Build\app.exe --conservative emulate': 'commands for your GPU, run by you; nothing checks them',
}

VARIANTS = []

COMPILES = []
