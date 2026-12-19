"""Ships the renders of the named lessons only (python3 ship_lessons.py 56 120), with ship_renders.py's own rewrite."""
import sys
from frgpaths import COURSE_DIR, REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
sys.argv = [sys.argv[0], COURSE_DIR] + sys.argv[1:]
sys.path.insert(0, f'{REF_DIR}/tools')
import ship_renders as s
for lesson in sys.argv[2:]:
    src = s.BUNDLE / 'lessons' / lesson / 'renders'
    keep_out = s.noship(src)
    for f in sorted(src.rglob('*')):
        if f.is_dir() or f.suffix in s.SKIP_SUFFIX or '__pycache__' in f.parts or f.name == '.noship': continue
        if f.relative_to(src).as_posix() in keep_out:
            gone = s.OUT / lesson / f.relative_to(src)
            if gone.exists(): gone.unlink(); print('  removed', gone)
            continue
        try: text = f.read_text()
        except UnicodeDecodeError: continue
        dest = s.OUT / lesson / f.relative_to(src)
        dest.parent.mkdir(parents=True, exist_ok=True)
        new = s.rewrite(text, f.name, lesson)
        if not dest.exists() or dest.read_text() != new:
            dest.write_text(new); print('  shipped', dest)
        if f.name.endswith('.sh'): dest.chmod(0o755)
