"""ship_one.py NN: ships one lesson's renders into the course (lessons/renders/NN) with ship_renders.py's own code for
one lesson (its rewrite, notes, .noship and .bin rules; what is gone from the bundle goes from the course), without
touching the others. (From the Lesson 56 pilot's ship56.py.)"""
import sys
from frgpaths import COURSE_DIR, REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
sys.dont_write_bytecode = True   # no __pycache__ in the bundle's tools/ from the import below (6 December)
lesson = sys.argv[1]
sys.argv = ['ship_renders.py', COURSE_DIR]
sys.path.insert(0, f'{REF_DIR}/tools')
import ship_renders as S
n = S.ship_lesson(S.BUNDLE / 'lessons' / lesson / 'renders', lesson)
print(n, 'files shipped to', S.OUT / lesson)
