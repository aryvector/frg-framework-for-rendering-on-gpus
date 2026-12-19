"""Helpers for the Windows ports of the FRG tools (flock(1) does not exist in Git Bash):
    with Lock('work/scratch/x.lock'): ...      waits for the lock
    Lock(path).try_acquire()                    True if taken now, else False (heavy.py's slots)"""
import fcntl  # win/venv's stand-in on Windows, the real module on Linux
from pathlib import Path


class Lock:
    def __init__(self, path):
        self.path = Path(path)

    def try_acquire(self):
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.f = open(self.path, 'w')
        try:
            fcntl.flock(self.f, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return True
        except (BlockingIOError, OSError):
            self.f.close()
            return False

    def __enter__(self):
        self.path.parent.mkdir(parents=True, exist_ok=True)
        self.f = open(self.path, 'w')
        fcntl.flock(self.f, fcntl.LOCK_EX)
        return self

    def __exit__(self, *exc):
        self.f.close()


def bat_env(extra=None):
    """The environment for running a course .bat as the learner does, from a normal Windows prompt: Git Bash's Unix
    folders (usr/bin, mingw64/bin) leave PATH, or `find`, `sort` and the like in the .bat resolve to the Unix tools."""
    import os
    def unix(p):
        p = p.lower().replace('\\', '/').rstrip('/') + '/'
        return '/git/usr/' in p or '/git/mingw64/' in p or p.endswith('/git/bin/')
    path = [p for p in os.environ['PATH'].split(os.pathsep) if not unix(p)]
    return {**os.environ, 'PATH': os.pathsep.join(path), **(extra or {})}
