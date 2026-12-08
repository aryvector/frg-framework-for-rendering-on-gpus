# Lesson 64: the page blocks that are not run. Read by frgtools/traces.py 64. The lesson's answer is two apps, so its
# own mistakes are measured by appvariants.py, each a patch of an app (renders/variants/*.patch), and the By-hand
# answers about them quote renders/appvariants.out; the byhand_ traces check their arithmetic. No wrong version of the
# reference engine is described on the page, so there is none here.

NOT_CODE = {
    'RunApps.bat 64': 'a command for the course folder; its output is sim/final.txt',
}

VARIANTS = []

COMPILES = [
    # Step 10, By hand: a Spark without its two unused words is 24 bytes, and the answer's static_assert stops the build
    ('spark_24_bytes',
     '#include <cstdint>\n'
     'struct Spark { int32_t position[2]; int32_t velocity[2]; uint32_t age; uint32_t life; };\n'
     'static_assert(sizeof(Spark) == 32u, "the shaders\' Spark is 32 bytes");\n'
     'int main() { return 0; }\n',
     'error', 'error C2338: static assertion failed'),
]
