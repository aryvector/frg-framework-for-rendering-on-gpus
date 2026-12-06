# Lesson 03: the page's blocks that are not run by traces.cpp. The GLSL blocks are traces.cpp's //== blocks, each
# checked there to be the file make.py or turn/variants.py ran. Read by frgtools/traces.py 03.
NOT_CODE = {
    'shadertool.bat --file triangle.frag --vert triangle.vert --headless --out smooth.png --size 256 256':
        'a command for the terminal; make.py runs it as shadertool.bat (make.out lines 1-4)',
    'shadertool.bat --file triangle.frag --geometry plane --headless --out nowire.png --size 256 256':
        'a command for the terminal; make.py runs it as shadertool.bat (make.out lines 13-29)',
    'shadertool.bat --file yours.frag --check shader-specs/lesson03.spec --verbose':
        "a command for the terminal; the simulation runs it on the answer (sim/summary.json)",
    'shadertool.bat --file corners.frag --vert corners.vert --check shader-specs/lesson03-corners.spec --verbose':
        'a command for the terminal; turn/variants.py runs it as shadertool.bat (renders/turn.out)',
}
