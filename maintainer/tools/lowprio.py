"""lowprio.py PID: env.sh runs it on the Git Bash shell of every command, so the shell and every program it starts
(Windows children inherit both) get:
- CPU affinity: every logical CPU except the last FREE ones, always (learner 15 Dec: six agents at once, but leave a
  little for the browser; 8 of 12, learner 15 Dec). This machine: 12 logical CPUs, batch work on 0-7.
- below normal priority, only while the file LOWPRIO exists (learner gaming, 13 Dec)."""
import ctypes, os, sys
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

FREE = 4
k32 = ctypes.WinDLL('kernel32', use_last_error=True)
k32.OpenProcess.restype = ctypes.c_void_p
PROCESS_SET_INFORMATION, PROCESS_QUERY_INFORMATION, BELOW_NORMAL_PRIORITY_CLASS = 0x0200, 0x0400, 0x4000
h = k32.OpenProcess(PROCESS_SET_INFORMATION | PROCESS_QUERY_INFORMATION, False, int(sys.argv[1]))
if not h: sys.exit(f'lowprio: cannot open {sys.argv[1]} (error {ctypes.get_last_error()})')
h = ctypes.c_void_p(h)
n = os.cpu_count() or 1
if n > FREE + 2 and not k32.SetProcessAffinityMask(h, ctypes.c_size_t((1 << (n - FREE)) - 1)):
    sys.exit(f'lowprio: affinity of {sys.argv[1]} not set (error {ctypes.get_last_error()})')
if os.path.exists(f"{TOOLS_DIR}/LOWPRIO") and not k32.SetPriorityClass(h, BELOW_NORMAL_PRIORITY_CLASS):
    sys.exit(f'lowprio: could not lower {sys.argv[1]} (error {ctypes.get_last_error()})')
k32.CloseHandle(h)
