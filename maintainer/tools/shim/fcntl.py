"""Windows stand-in for the two fcntl.flock uses in the FRG tools (traces.py): an exclusive lock on byte 0 of a lock
file, held until LOCK_UN or the file is closed. Python's real fcntl does not exist on Windows."""
import msvcrt, os, time

LOCK_SH, LOCK_EX, LOCK_NB, LOCK_UN = 1, 2, 4, 8


def flock(f, op):
    fd = f if isinstance(f, int) else f.fileno()
    os.lseek(fd, 0, os.SEEK_SET)
    if op & LOCK_UN:
        msvcrt.locking(fd, msvcrt.LK_UNLCK, 1)
        return
    while True:
        try:
            msvcrt.locking(fd, msvcrt.LK_NBLCK, 1)
            return
        except OSError:
            if op & LOCK_NB:
                raise BlockingIOError('locked')
            time.sleep(0.2)
