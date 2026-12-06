"""Lesson 04 (a shader lesson): its code blocks are GLSL and shadertool commands, none of them C++. Each GLSL block is
checked by claims.py (section 1) to be, character for character, part of a shader that make.py or turn/variants.py
renders; their outputs are make.out and turn/variants.out. traces.cpp holds the page's arithmetic, worked again."""
NOT_CODE = {
    '#version 450': 'GLSL: renders/uv.frag, rendered by make.py (make.out: byte-identical to 04-uv.png)',
    'vec2 uv = gl_FragCoord.xy / pc.u_resolution;': 'GLSL: part of renders/hard.frag, rendered by make.py (04-hard.png)',
    'float inside = 1.0 - smoothstep(0.195, 0.205, dist);   // 1 inside, 0 outside, a soft edge between':
        'GLSL: part of renders/smooth.frag, rendered by make.py (04-smooth.png)',
    'float red  = 1.0 - smoothstep(0.19, 0.21, distance(uv, vec2(0.4, 0.5)));': 'GLSL: part of renders/two.frag, rendered by make.py (04-two.png)',
    'float aspect = pc.u_resolution.x / pc.u_resolution.y;   // 2 for a 2:1 picture': 'GLSL: part of renders/aspect.frag, checked by make.py (4 of 4)',
    'void main()': 'GLSL: the body of turn/ring.frag, checked by turn/variants.py (13 of 13)',
    'shadertool.bat --file yours.frag --headless --out ramp.png --size 4 4': 'a Windows command; make.py runs it on each step shader (make.out)',
    'shadertool.bat --file yours.frag --check shader-specs/lesson04.spec --verbose': 'a Windows command; make.py runs it on Steps 8 to 10 (make.out: the same text as the simulation)',
    'shadertool.bat --file ring.frag --check shader-specs/lesson04-ring.spec --verbose': 'a Windows command; turn/variants.py runs it without --verbose on the answer and each mistake (variants.out)',
}
