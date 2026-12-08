# Lesson 56: the page blocks that are not run, and the wrong versions its further cases describe. Read by
# frgtools/traces.py 56. The lesson's answer is two apps, so its own mistakes are measured by appvariants.py, each a
# patch of the app (renders/variants/*.patch); the one wrong version here is Lesson 55's DispatchFor rounding down, a
# change to the reference engine, which the page's group counts (Steps 11 and 18) are checked against.

NOT_CODE = {
    'layout(set = 0, binding = 0, rgba8) uniform writeonly image2D img;':
        'GLSL: line 6 of the answer shader, answer/a/Source/Shaders/postcard.comp, which RunApps compiled in every run',
    'RunApps.bat 56': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = [
    # Steps 11 and 18: the groups rounded down (runs a01 and b01 measure what the apps then draw)
    ('dispatch_rounds_down', 'refimpl',
     'return b == 0u ? 0u : a / b + (a % b != 0u ? 1u : 0u); };',
     'return b == 0u ? 0u : a / b; };'),
]

COMPILES = []
