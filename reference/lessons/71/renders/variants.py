# Lesson 71: the page blocks that are not run. Read by frgtools/traces.py 71. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py (each a patch of the app, renders/variants/*.patch) and repeat.py (each
# --mistake run); no wrong version of the engine is described, so there are no variants here.

NOT_CODE = {
    'shadertool.bat --check-image Apps\\71a\\Output\\LightMeter_frame0000.png --spec Apps\\71a\\expected.spec':
        'a command for the course folder; what it prints for each --mistake run is in renders/repeat.out',
    'RunApps.bat 71': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = []
