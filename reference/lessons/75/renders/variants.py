# Lesson 75: the page blocks that are not run. Read by frgtools/traces.py 75. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'RunApps.bat 75': 'a command for the course folder; its output is sim/final.txt',
    'layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Material { vec4 colour; };':
        "GLSL: lines of measure75.cpp's first shader (kFollow), run by make.py (make.out 1-5: 8 of 8)",
}

VARIANTS = []

COMPILES = []
