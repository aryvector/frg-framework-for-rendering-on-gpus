# Windows shim for the FRG maintainer tools (written on Linux): files and stdout keep '\n' line endings, as on Linux,
# so rebuilt pages and kept outputs stay byte-identical. Text read uses UTF-8 through PYTHONUTF8=1 (maintainer/env.sh).
import builtins, io, sys

_open = builtins.open

def _open_lf(file, mode='r', buffering=-1, encoding=None, errors=None, newline=None, closefd=True, opener=None):
    if newline is None and 'b' not in mode and any(c in mode for c in 'wax+'):
        newline = '\n'
    return _open(file, mode, buffering, encoding, errors, newline, closefd, opener)

builtins.open = io.open = _open_lf
for _s in (sys.stdout, sys.stderr):
    try:
        _s.reconfigure(newline='\n')
    except (AttributeError, ValueError):
        pass
