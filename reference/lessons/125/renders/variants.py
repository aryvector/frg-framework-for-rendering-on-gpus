# Lesson 125: the page blocks that are not run. Read by frgtools/traces.py 125. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a change to the finished app (renders/variants/*.patch); no wrong
# version of the engine is described, so there are no variants here.

NOT_CODE = {
    'scene.vert   layout(location = 0) in vec3 inPos;': 'GLSL declarations copied from renders/shaders/, which make.py compiles and runs (make.out)',
    'RunApps.bat 125': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = []
