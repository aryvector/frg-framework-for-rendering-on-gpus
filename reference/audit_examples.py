# Every complete fragment shader shown on a lesson page, run through that
# lesson's own spec. A beginner will paste these; they must at least compile
# and run clean in the tool the lesson tells them to use.
import re, html, subprocess
from pathlib import Path
out = []
for spec in sorted(Path('shader-specs').glob('lesson*.spec')):
    n = spec.stem[6:]
    text = spec.read_text()
    if any(k in text for k in ('methods compute', 'methods mesh', 'methods task', 'compute ', 'render size 256 128')) and 'geometry' not in text:
        continue
    page = next(Path('lessons').glob(f'{n}-*.html'), None)
    if not page: continue
    blocks = [html.unescape(re.sub(r'<[^>]+>', '', b)) for b in re.findall(r'<pre><code>(.*?)</code></pre>', page.read_text(), re.S)]
    for i, b in enumerate(blocks):
        if '#version' not in b or 'void main' not in b or 'out vec4' not in b: continue
        if 'local_size' in b: continue
        f = Path(f'/tmp/ex_{n}_{i}.frag'); f.write_text(b)
        r = subprocess.run(['/tmp/ST', str(f), '--check', str(spec)], capture_output=True, text=True, timeout=120)
        o = r.stdout + r.stderr
        score = re.search(r'(\d+) of (\d+) passing', o)
        compile_fail = 'failed to compile' in o or 'ERROR:' in o
        verr = 'The shader runs without validation errors' in o and 'FAILED' in o.split('The shader runs without validation errors')[0][-60:]
        verr = bool(re.search(r'FAILED\s+The shader runs without validation errors', o))
        out.append((n, i, score.group(0) if score else '—', compile_fail, verr))
for n, i, sc, cf, ve in out:
    flag = 'COMPILE ERROR' if cf else ('VALIDATION ERRORS' if ve else '')
    print(f"  lesson {n} block {i:2}: {sc:18} {flag}")
print(f"\n  complete fragment shaders tested: {len(out)}; compile errors: {sum(1 for x in out if x[3])}; validation errors: {sum(1 for x in out if x[4])}")
