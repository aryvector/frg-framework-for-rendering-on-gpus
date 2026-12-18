# Lesson 141: the page blocks that are not run. Read by frgtools/traces.py 141. The lesson's answer is two apps, so its
# mistakes are measured by appvariants.py, each a patch of the app (renders/variants/*.patch); no wrong version of the
# engine is described, so there are no variants here.

NOT_CODE = {
    'estimate = g(w1) / (p_lobe(w1) + p_light(w1))  +  g(w2) / (p_lobe(w2) + p_light(w2))':
        'a formula, not code: the balance heuristic, as Step 14 writes it in C++ and the apps in GLSL',
    'RunApps.bat 141': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = []
