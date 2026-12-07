"""read_page(path, **kw): a page's text, as Path.read_text(**kw) gives it. While lesson.py replaces a page, Windows refuses to
open it for a moment (PermissionError): try again, for up to 10 s, as simulate.read_whole does. The page checks of
tools/check_pages.py read their pages through it."""
import time
from pathlib import Path


def read_page(path, **kw):
    for i in range(50):
        try: return Path(path).read_text(**kw)
        except PermissionError:
            if i == 49: raise
            time.sleep(0.2)
