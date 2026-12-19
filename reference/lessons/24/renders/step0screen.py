"""Lesson 24, Step 8: what the console shows for `TestEngine.bat 24` before anything of Lesson 24 is written.
    python step0screen.py COURSE > step0.out
(maintainer's: reads the bundle's answer and its simulate.py, which builds a step's state as lessons/24/sim does; does
not ship.)
Step 0's state is the answer up to Lesson 23, Lesson 24's functions missing, so TestEngine.bat runs each test in a
process of its own (--frg-isolate). This script starts itself again in a new, hidden console 200 columns wide, runs
TestEngine.bat 24 in it as a learner's prompt does, waits for it to end, and copies the console's screen: from the line
that starts the tests to the end, trailing spaces removed, and the console's code page (`chcp`) before and after the run.
Then the same run's stdout as bytes, read without any newline conversion, to name the line ends the console was given
(sim/step-0.txt is read with them converted).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`."""
import contextlib, ctypes, json, shutil, subprocess, sys, tempfile, time
from ctypes import wintypes
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

K = ctypes.windll.kernel32


class COORD(ctypes.Structure): _fields_ = [('X', ctypes.c_short), ('Y', ctypes.c_short)]
class SMALL_RECT(ctypes.Structure): _fields_ = [('L', ctypes.c_short), ('T', ctypes.c_short), ('R', ctypes.c_short), ('B', ctypes.c_short)]
class CSBI(ctypes.Structure):
    _fields_ = [('size', COORD), ('cursor', COORD), ('attr', wintypes.WORD), ('window', SMALL_RECT), ('max', COORD)]


def screen():
    """Every line of this console's screen buffer up to the cursor, trailing spaces removed."""
    out = K.GetStdHandle(-11)
    info = CSBI(); K.GetConsoleScreenBufferInfo(out, ctypes.byref(info))
    w, h = info.size.X, info.cursor.Y + 1
    buf = ctypes.create_unicode_buffer(w * h); got = wintypes.DWORD()
    K.ReadConsoleOutputCharacterW(out, buf, w * h, COORD(0, 0), ctypes.byref(got))
    text = buf.value[:got.value]
    return [text[i:i + w].rstrip() for i in range(0, len(text), w)]


def chcp():
    """What `chcp` says in this console (it asks the console, so its output can be captured)."""
    return subprocess.run(['cmd', '/c', 'chcp'], capture_output=True, text=True).stdout.strip()


def inner(frg, result):
    K.SetConsoleScreenBufferSize(K.GetStdHandle(-11), COORD(200, 3000))   # wide and tall: no line wraps or scrolls away
    before = (chcp(), K.GetConsoleOutputCP())
    code = subprocess.run(['cmd', '/c', str(Path(frg) / 'TestEngine.bat'), '24'], cwd=frg).returncode
    after = (chcp(), K.GetConsoleOutputCP())
    Path(result).write_text(json.dumps([screen(), code, before, after]), encoding='utf-8')


if sys.argv[1] == '--inner':
    inner(sys.argv[2], sys.argv[3]); sys.exit(0)

COURSE = sys.argv[1]
B = Path(REF_DIR); L = B / 'lessons' / '24'
sys.path.insert(0, str(B / 'lessonkit')); import simulate
T = Path(tempfile.mkdtemp(prefix='step0screen24-'))


class Reached(Exception): pass
real = simulate.test_engine
def at_step(v, *args):
    """simulate.run places the answer step by step and runs TestEngine after each; its first run is Step 0's."""
    raise Reached(Path(v))
simulate.test_engine = at_step
try:
    with contextlib.redirect_stdout(sys.stderr):      # simulate's own progress lines are not this run's output
        simulate.run(COURSE, '24', str(L / 'answer'), str(T / 'out'))
    sys.exit('Step 0 was never reached')
except Reached as e:
    v = e.args[0]

env = simulate.bat_env({'FRG_NO_RECORD': '1'})
si = subprocess.STARTUPINFO(); si.dwFlags = subprocess.STARTF_USESHOWWINDOW; si.wShowWindow = 0   # SW_HIDE
result = T / 'screen.json'
subprocess.run([sys.executable, str(Path(__file__).resolve()), '--inner', str(v), str(result)], env=env,
               creationflags=subprocess.CREATE_NEW_CONSOLE, startupinfo=si, timeout=3600)
lines, code, before, after = json.loads(result.read_text(encoding='utf-8'))
start = max((i for i, l in enumerate(lines) if l.startswith('Lesson 24')), default=0)
while lines and not lines[-1]: lines.pop()
print(f'== the console, TestEngine.bat 24 in Step 0\'s state (exit code {code}), from the line that starts the tests:')
print('\n'.join(lines[start:]))
print(f'== the console\'s code page: before TestEngine.bat 24, chcp says "{before[0]}" (GetConsoleOutputCP {before[1]}); '
      f'after it ends, "{after[0]}" ({after[1]})')
raw = subprocess.run(['cmd', '/c', str(v / 'TestEngine.bat'), '24'], cwd=v, env=env, capture_output=True).stdout
print('== the same run\'s stdout as bytes: line ends')
print(f'  CR CR LF: {raw.count(b"\r\r\n")}; CR LF alone: {raw.count(b"\r\n") - raw.count(b"\r\r\n")}; LF alone: '
      f'{raw.count(b"\n") - raw.count(b"\r\n")}')
first = raw.find(b'  FAILED')
print('  the first FAILED block\'s first 3 lines, as bytes: ' + repr(raw[first:raw.find(b'\n', raw.find(b'\n', raw.find(b'\n', first) + 1) + 1) + 1]))
shutil.rmtree(v.parent, ignore_errors=True)
shutil.rmtree(T, ignore_errors=True)
