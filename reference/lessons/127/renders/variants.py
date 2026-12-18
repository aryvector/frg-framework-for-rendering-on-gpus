# Lesson 127: the page blocks that are not run. Read by frgtools/traces.py 127. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'layout(set = 0, binding = 0, rgba8) uniform writeonly image2D frame;':
        "GLSL: lines 7 and 8 of renders/part1/shader.comp, which make.py compiles and runs (make.out)",
    'RunApps.bat 127': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = []
