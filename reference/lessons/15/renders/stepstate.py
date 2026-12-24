"""Lesson 15: two mistakes measured where a learner makes them, with the later steps' functions still missing, so that
TestEngine.bat 15 runs each test in a process of its own (--frg-isolate) and lists what is left to write.
    python stepstate.py write COURSE > writesum.out    Step 15's state; Buffer::Write checks the end as a sum,
                                                        `offset + data.size() > size_`. TestEngine.bat 15, twice.
    python stepstate.py ctrlc COURSE > ctrlc.out       Step 16's state; Queue::Submit drops the fence. TestEngine.bat 15
                                                        in a console of its own, stopped with Ctrl+C, then the prompt
                                                        answered: once Y, once N.
(maintainer's: reads the bundle's answer and its simulate.py, which builds a step's state as lessons/15/sim does; does
not ship.)
ctrlc: this script starts itself again in a new, hidden console, which runs TestEngine.bat 15 in it, as a learner's
prompt does. Once FrgTests.exe runs and the screen has not changed for 120 seconds, it sends CTRL_C_EVENT to every
process in the console (what pressing Ctrl+C does), waits 20 seconds, copies the screen, types the answer and Enter
into the console's input, waits 30 seconds, and copies the screen again. Printed: the screen from the line that starts
the tests, and how cmd /c TestEngine.bat 15 ended.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`."""
import contextlib, ctypes, json, os, shutil, subprocess, sys, tempfile, time
from ctypes import wintypes
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

K = ctypes.windll.kernel32 if sys.platform == "win32" else None   # ctrlc only


class COORD(ctypes.Structure): _fields_ = [('X', ctypes.c_short), ('Y', ctypes.c_short)]
class SMALL_RECT(ctypes.Structure): _fields_ = [('L', ctypes.c_short), ('T', ctypes.c_short), ('R', ctypes.c_short), ('B', ctypes.c_short)]
class CSBI(ctypes.Structure):
    _fields_ = [('size', COORD), ('cursor', COORD), ('attr', wintypes.WORD), ('window', SMALL_RECT), ('max', COORD)]
class KEY(ctypes.Structure):
    _fields_ = [('down', wintypes.BOOL), ('repeat', wintypes.WORD), ('vk', wintypes.WORD), ('scan', wintypes.WORD),
                ('char', wintypes.WCHAR), ('state', wintypes.DWORD)]
class INPUT_RECORD(ctypes.Structure): _fields_ = [('type', wintypes.WORD), ('key', KEY)]


def screen():
    """Every line of this console's screen buffer up to the cursor, trailing spaces removed."""
    out = K.GetStdHandle(-11)
    info = CSBI(); K.GetConsoleScreenBufferInfo(out, ctypes.byref(info))
    w, h = info.size.X, info.cursor.Y + 1
    buf = ctypes.create_unicode_buffer(w * h); got = wintypes.DWORD()
    K.ReadConsoleOutputCharacterW(out, buf, w * h, COORD(0, 0), ctypes.byref(got))
    text = buf.value[:got.value]
    return [text[i:i + w].rstrip() for i in range(0, len(text), w)]


def type_keys(text):
    """Key presses into this console's input, as if typed."""
    recs = (INPUT_RECORD * (2 * len(text)))()
    for i, ch in enumerate(text):
        vk = 0x0D if ch == '\r' else ord(ch.upper())
        for j, down in enumerate((True, False)):
            r = recs[2 * i + j]; r.type = 1; r.key.down = down; r.key.repeat = 1; r.key.vk = vk; r.key.char = ch
    n = wintypes.DWORD()
    K.WriteConsoleInputW(K.GetStdHandle(-10), recs, len(recs), ctypes.byref(n))


def running(name):
    """Whether a process of this name is attached to this console (not some other run's)."""
    pids = (wintypes.DWORD * 64)(); n = K.GetConsoleProcessList(pids, 64)
    for pid in pids[:n]:
        out = subprocess.run(['tasklist', '/FI', f'PID eq {pid}', '/NH', '/FO', 'CSV'], capture_output=True, text=True).stdout
        if out.lower().startswith(f'"{name.lower()}"'): return True
    return False


def inner(frg, answer, result):
    K.SetConsoleCtrlHandler(None, False)           # Ctrl+C handled again: a parent with a process group of its own passes
                                                  # on "ignore Ctrl+C", and a learner's prompt does not ignore it
    p = subprocess.Popen(['cmd', '/c', str(Path(frg) / 'TestEngine.bat'), '15'], cwd=frg)
    K.SetConsoleCtrlHandler(None, True)            # this script itself ignores Ctrl+C; the run started before it does not
    still, last = 0, None
    while p.poll() is None:
        time.sleep(10)
        lines = screen()
        still = still + 10 if lines == last else 0
        last = lines
        if still >= 120 and running('FrgTests.exe'): break
    log = []
    if p.poll() is None:
        K.GenerateConsoleCtrlEvent(0, 0)          # CTRL_C_EVENT to every process attached to this console
        time.sleep(20)
        log.append(('after Ctrl+C', screen(), p.poll(), running('FrgTests.exe')))
        type_keys(answer + '\r')
        time.sleep(30)
        log.append((f'after answering {answer}', screen(), p.poll(), running('FrgTests.exe')))
    else:
        log.append(('it ended before Ctrl+C was sent', screen(), p.poll(), False))
    if p.poll() is None: subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)
    Path(result).write_text(json.dumps(log), encoding='utf-8')


if sys.argv[1] == '--inner':
    inner(sys.argv[2], sys.argv[3], sys.argv[4]); sys.exit(0)

MODE, COURSE = sys.argv[1], sys.argv[2]
B = Path(REF_DIR); L = B / 'lessons' / '15'
sys.path.insert(0, str(B / 'lessonkit')); import simulate
STEP, FILE, OLD, NEW = {
    'write': (15, 'src/Resources/Buffer.cpp', '    if (offset > size_ || data.size() > size_ - offset)\n',
              '    if (offset + data.size() > size_)\n'),
    'ctrlc': (16, 'src/Devices/Device.cpp', '    FRG_CHECK(vkQueueSubmit2(handle_, 1u, &submit, fence));\n',
              '    FRG_CHECK(vkQueueSubmit2(handle_, 1u, &submit, VK_NULL_HANDLE));\n')}[MODE]
T = Path(tempfile.mkdtemp(prefix='stepstate15-'))
shutil.copytree(L / 'answer', T / 'answer')
f = T / 'answer' / FILE; s = f.read_text(); assert s.count(OLD) == 1; f.write_text(s.replace(OLD, NEW))


class Reached(Exception): pass
real = simulate.test_engine
calls = []
def at_step(v, *args):
    """simulate.run places the answer step by step and runs TestEngine after each; only the step asked for runs."""
    steps = [0] + sorted(int(k) for k in json.loads((T / 'out' / 'chunks.json').read_text()))
    k = steps[len(calls)]; calls.append(k)
    if k < STEP: return subprocess.CompletedProcess([], 0, '', '')
    raise Reached(Path(v))
simulate.test_engine = at_step
try:
    with contextlib.redirect_stdout(sys.stderr):      # simulate's own progress lines are not this run's output
        simulate.run(COURSE, '15', str(T / 'answer'), str(T / 'out'))
    sys.exit('the step was never reached')
except Reached as e:
    v = e.args[0]

print(f'== Step {STEP}\'s state (the answer up to Step {STEP}; later functions missing), with: {NEW.strip()}', flush=True)
if MODE == 'write':
    for i in (1, 2):
        r = real(v, '15')
        print(f'== TestEngine.bat 15, run {i}: exit code {r.returncode}')
        out = r.stdout.splitlines()
        first = next(i for i, l in enumerate(out) if l.startswith('Lesson 15'))
        last = next(i for i, l in enumerate(out) if l.startswith('Not implemented yet'))
        print('\n'.join(out[first:last + 1]), flush=True)
else:
    env = simulate.bat_env({'FRG_NO_RECORD': '1'})
    si = subprocess.STARTUPINFO(); si.dwFlags = subprocess.STARTF_USESHOWWINDOW; si.wShowWindow = 0   # SW_HIDE
    for answer in ('Y', 'N'):
        result = T / f'screen-{answer}.json'
        subprocess.run([sys.executable, str(Path(__file__).resolve()), '--inner', str(v), answer, str(result)], env=env,
                       creationflags=subprocess.CREATE_NEW_CONSOLE, startupinfo=si, timeout=3600)
        for what, lines, code, frg in json.loads(result.read_text(encoding='utf-8')):
            start = max((i for i, l in enumerate(lines) if l.startswith('Lesson 15')), default=0)
            print(f'== run answering {answer}, the screen {what} (from the line that starts the tests):')
            print('\n'.join(lines[start:]))
            print(f'== cmd /c TestEngine.bat 15: ' + ('still running' if code is None else f'ended, exit code {code & 0xFFFFFFFF:#x}')
                  + f'; FrgTests.exe {"still running" if frg else "not running"}', flush=True)
shutil.rmtree(v.parent, ignore_errors=True)
shutil.rmtree(T, ignore_errors=True)
