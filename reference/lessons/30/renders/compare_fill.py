"""fill.comp, compiled, against the words RawCompute.hpp embeds: the GLSL the page shows is the shader the tests run.
    python compare_fill.py <your course folder>      (glslangValidator from the Vulkan SDK on PATH)
Run on Windows 11 with the Vulkan SDK 1.4.357's glslangValidator 16.4.0."""
import os, re, struct, subprocess, sys, tempfile
from pathlib import Path
course = Path(sys.argv[1]); here = Path(__file__).resolve().parent
src = (course / 'frg' / 'tests' / 'RawCompute.hpp').read_text(encoding='utf-8')
m = re.search(r'k_fill_comp\[\] = \{(.*?)\};', src, re.S)
words = [int(x, 16) for x in re.findall(r'0x([0-9a-fA-F]+)u', m.group(1))]
with tempfile.TemporaryDirectory() as d:
    spv = os.path.join(d, 'fill.spv')
    subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', str(here / 'fill.comp'), '-o', spv],
                   check=True, capture_output=True)
    b = Path(spv).read_bytes()
w = list(struct.unpack('<%dI' % (len(b) // 4), b))
print(f'== fill.comp compiled: {len(w)} words, ' + ('the same as k_fill_comp in RawCompute.hpp' if w == words else 'DIFFERENT from k_fill_comp'))
