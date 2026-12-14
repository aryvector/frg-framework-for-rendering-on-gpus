"""Fixit 57a's page, checked on Windows 11 (Vulkan SDK 1.4.357, lavapipe `llvmpipe (LLVM 21.1.7, 256 bits)`): blur.comp as
given, fixed, with the right halo's load left out (three runs: what an unwritten entry holds is not promised), and with
the left halo loading the group's first column, each run through fixit.spec by the course's shadertool.bat (256 by 64,
groups of 64 by 1); then row 32's grey at columns 63, 64, 127, 128 and 191 of the picture it checked.
Not in your copy: it reads the fixed file (the answer) and imports the maintainer's tools.
    python3 halo.py COURSE > halo.out"""
import shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
W = Path(tempfile.mkdtemp(prefix='f57a-'))
SPEC = next(C.glob('originals/fixit/57a-*/fixit.spec'))
GIVEN = next(C.glob('originals/fixit/57a-*/blur.comp')).read_text()
FIXED = (H / 'fixed' / 'blur.comp').read_text()
RIGHT = '        tile[65] = Source(p.x + 1);'
LEFT = '        tile[0] = Source(p.x - 1);'
assert GIVEN.count(RIGHT) == 1 and GIVEN.count(LEFT) == 1
RIGHT_IF = '    if (lx == 63)\n' + RIGHT
assert GIVEN.count(RIGHT_IF) == 1
VARIANTS = [('as given', GIVEN), ('fixed', FIXED),
            ('right halo left out, run 1', GIVEN.replace(RIGHT_IF, '')),
            ('right halo left out, run 2', GIVEN.replace(RIGHT_IF, '')),
            ('right halo left out, run 3', GIVEN.replace(RIGHT_IF, '')),
            ('left halo = Source(p.x)', GIVEN.replace(LEFT, '        tile[0] = Source(p.x);'))]
for name, src in VARIANTS:
    f = W / 'blur.comp'; f.write_text(src)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(SPEC)], cwd=W,
                       capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    out = r.stdout + r.stderr
    count = next((l.strip() for l in out.splitlines() if 'passing' in l), out.strip()[-300:])
    failed = [l.split('FAILED', 1)[1].strip() for l in out.splitlines() if l.strip().startswith('FAILED')]
    im = Image.open(W / '.frg_check.png').convert('RGB')
    greys = ', '.join(f'{x}: {im.getpixel((x, 32))[0]}' for x in (63, 64, 127, 128, 191))
    print(f'{name}\n  fixit.spec: {count}\n  failed: {"; ".join(failed) or "none"}\n  row 32, column: grey  {greys}')
shutil.rmtree(W, ignore_errors=True)
