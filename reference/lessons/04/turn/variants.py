"""Lesson 04's Your turn: each variant is one mistake made in the solution, ring.frag; the ring's checks must fail on
each, with a title that points at the mistake. python variants.py COURSE > variants.out
Made on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe (the layer and device are printed at the end); each
run is shadertool.bat, as typed at a prompt, in a fresh folder of its own, so the .frg_check.png that --check writes
never lands in the course folder; FRG_NO_RECORD keeps the runs out of the course's progress files."""
import os, re, subprocess, sys, tempfile
sys.stdout.reconfigure(newline='\n')                  # variants.out has the same line ends on every system
from pathlib import Path
C = Path(sys.argv[1]); H = Path(__file__).resolve().parent
REF = (H / 'ring.frag').read_text()
V = [
    ('a disc: no inner circle', '    float ring = outsideInner * insideOuter;', '    float ring = insideOuter;'),
    ('hard edges, with step', '    float outsideInner = smoothstep(0.275, 0.285, d);          // 0 inside the inner circle, 1 beyond it\n    float insideOuter = 1.0 - smoothstep(0.315, 0.325, d);', '    float outsideInner = step(0.28, d);\n    float insideOuter = 1.0 - step(0.32, d);'),
    ('the inner edge hard', '    float outsideInner = smoothstep(0.275, 0.285, d);', '    float outsideInner = step(0.28, d);'),
    ('a square, the larger offset', '    float d = distance(uv, vec2(0.5, 0.5));', '    float d = max(abs(uv.x - 0.5), abs(uv.y - 0.5));'),
    ('too thick: 0.25 to 0.35', '    float outsideInner = smoothstep(0.275, 0.285, d);          // 0 inside the inner circle, 1 beyond it\n    float insideOuter = 1.0 - smoothstep(0.315, 0.325, d);', '    float outsideInner = smoothstep(0.245, 0.255, d);\n    float insideOuter = 1.0 - smoothstep(0.345, 0.355, d);'),
    ('an if', '    float ring = outsideInner * insideOuter;                   // both at once: on the ring\n    out_color = vec4(vec3(ring), 1.0);', '    if (d > 0.28 && d < 0.32) out_color = vec4(1.0); else out_color = vec4(0.0, 0.0, 0.0, 1.0);'),
    ('off centre, at (0.45, 0.5)', '    float d = distance(uv, vec2(0.5, 0.5));', '    float d = distance(uv, vec2(0.45, 0.5));'),
    ('either, not both: added', '    float ring = outsideInner * insideOuter;', '    float ring = outsideInner + insideOuter;'),
    ('red only', '    out_color = vec4(vec3(ring), 1.0);', '    out_color = vec4(ring, 0.0, 0.0, 1.0);'),
    ('pixels, not uv', '    vec2 uv = gl_FragCoord.xy / pc.u_resolution;', '    vec2 uv = gl_FragCoord.xy;'),
]
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    with tempfile.TemporaryDirectory() as d:
        r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check',
                            str(C / 'shader-specs' / 'lesson04-ring.spec')], cwd=d, capture_output=True, text=True,
                           encoding='utf-8', errors='replace', env=dict(os.environ, FRG_NO_RECORD='1'))
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    return count, failed
c, f = run(REF, 'solution')
print(f'{"the solution":28s} {c}  failing: {f}')
for name, a, b in V:
    assert REF.count(a) == 1, name
    c, f = run(REF.replace(a, b), name)
    print(f'{name:28s} {c}  failing: {f}')
# Which validation layer and which device these runs used, as the Vulkan loader reports them.
info = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
layer = re.search(r'^VK_LAYER_KHRONOS_validation .*?(\d+\.\d+\.\d+)\s+version', info, re.M)
device = re.search(r'deviceName\s*=\s*(.*)', info)
print(f"validation layer: VK_LAYER_KHRONOS_validation {layer.group(1) if layer else 'not found'}; "
      f"device: {device.group(1).strip() if device else 'not found'}")
