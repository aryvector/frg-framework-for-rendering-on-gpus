"""hiddendesk.py CMD...: runs CMD on a hidden Windows desktop ("frg-hidden"), so a window it opens (an app's --window
run) never shows on the learner's screen or takes the keyboard from a game. The desktop is in the same window station,
so lavapipe renders and GLFW makes its window as usual; only nobody sees it. Child processes inherit the desktop.
stdin, stdout and stderr are passed through; the exit code is CMD's. Used by heavy.py (12 Dec, learner was gaming)."""
import ctypes, msvcrt, os, shutil, subprocess, sys
from ctypes import wintypes as W
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

k32 = ctypes.WinDLL('kernel32', use_last_error=True)
u32 = ctypes.WinDLL('user32', use_last_error=True)
DESKTOP = 'frg-hidden'
GENERIC_ALL = 0x10000000
STARTF_USESTDHANDLES = 0x100
INFINITE = 0xFFFFFFFF
# switch: the file maintainer/tools/LOWPRIO present = below normal (the learner is gaming), absent = normal
BELOW_NORMAL_PRIORITY_CLASS = 0x4000 if os.path.exists(f"{TOOLS_DIR}/LOWPRIO") else 0


class STARTUPINFOW(ctypes.Structure):
    _fields_ = [('cb', W.DWORD), ('lpReserved', W.LPWSTR), ('lpDesktop', W.LPWSTR), ('lpTitle', W.LPWSTR),
                ('dwX', W.DWORD), ('dwY', W.DWORD), ('dwXSize', W.DWORD), ('dwYSize', W.DWORD),
                ('dwXCountChars', W.DWORD), ('dwYCountChars', W.DWORD), ('dwFillAttribute', W.DWORD),
                ('dwFlags', W.DWORD), ('wShowWindow', W.WORD), ('cbReserved2', W.WORD), ('lpReserved2', ctypes.c_void_p),
                ('hStdInput', W.HANDLE), ('hStdOutput', W.HANDLE), ('hStdError', W.HANDLE)]


class PROCESS_INFORMATION(ctypes.Structure):
    _fields_ = [('hProcess', W.HANDLE), ('hThread', W.HANDLE), ('dwProcessId', W.DWORD), ('dwThreadId', W.DWORD)]


u32.CreateDesktopW.restype = W.HANDLE
u32.CreateDesktopW.argtypes = [W.LPCWSTR, W.LPCWSTR, ctypes.c_void_p, W.DWORD, W.DWORD, ctypes.c_void_p]
k32.CreateProcessW.argtypes = [W.LPCWSTR, W.LPWSTR, ctypes.c_void_p, ctypes.c_void_p, W.BOOL, W.DWORD, ctypes.c_void_p,
                               W.LPCWSTR, ctypes.POINTER(STARTUPINFOW), ctypes.POINTER(PROCESS_INFORMATION)]


def std_handle(fd):
    try:
        h = msvcrt.get_osfhandle(fd)
    except OSError:
        return None   # no such stream (closed): the child gets none either
    os.set_handle_inheritable(h, True)
    return h


def run_hidden(args):
    """Runs args (a list, as for subprocess) on the hidden desktop and returns its exit code."""
    desk = u32.CreateDesktopW(DESKTOP, None, None, 0, GENERIC_ALL, None)   # opens it when it already exists
    if not desk: raise OSError(ctypes.get_last_error(), 'CreateDesktopW failed')
    try:
        si = STARTUPINFOW(); si.cb = ctypes.sizeof(si); si.lpDesktop = 'WinSta0\\' + DESKTOP
        si.dwFlags = STARTF_USESTDHANDLES
        si.hStdInput, si.hStdOutput, si.hStdError = (std_handle(i) for i in (0, 1, 2))
        pi = PROCESS_INFORMATION()
        # CreateProcessW looks in its own exe's folder before PATH (it found the base Python, not win/venv's): use PATH
        exe = shutil.which(args[0]) or args[0]
        line = ctypes.create_unicode_buffer(subprocess.list2cmdline([exe] + list(args[1:])))
        # below normal priority, inherited by its children: the learner's game keeps the CPU first (13 Dec)
        if not k32.CreateProcessW(None, line, None, None, True, BELOW_NORMAL_PRIORITY_CLASS, None, None, ctypes.byref(si),
                                  ctypes.byref(pi)):
            raise OSError(ctypes.get_last_error(), f'CreateProcessW failed for {args[0]}')
        try:
            k32.WaitForSingleObject(pi.hProcess, INFINITE)
            code = W.DWORD(); k32.GetExitCodeProcess(pi.hProcess, ctypes.byref(code))
            return code.value
        finally:
            k32.CloseHandle(pi.hThread); k32.CloseHandle(pi.hProcess)
    finally:
        u32.CloseDesktop(desk)


if __name__ == '__main__':
    if not sys.argv[1:]: raise SystemExit(__doc__)
    sys.exit(run_hidden(sys.argv[1:]))
