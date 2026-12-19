# Lesson 146: the page blocks that are not run. Read by frgtools/traces.py 146. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'c_k = (albedo / pi) x I_k x cos(theta) / d^2': 'a formula; Part 1\'s program works it for every light and pixel (renders/make.out)',
    'RunApps.bat 146': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = []
