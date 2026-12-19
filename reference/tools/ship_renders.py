"""Ships each lesson's measurements into the course, so that what a page cites under renders/ can be opened.
    python3 ship_renders.py COURSE
For every reference/lessons/NN/renders, the text files (programs, scripts, outputs, shaders) go to
COURSE/lessons/renders/NN/, the same names. Pictures are left out (the pages show them from lessons/images/), and so are
.err files and caches; a .bin file (a measurement's input) goes only when a text file beside it names it, and every file named in that lesson's renders/.noship (one name per line, relative to renders/:
the answer's shaders and anything that prints the answer, kept for the maintainer). Paths into the maintainers' folder are rewritten to name it, not this machine: a make.sh that
builds against an answer or the reference engine says ${MAINTAINERS}/..., a Python script 'MAINTAINERS/...'. The
course's lessons/renders/README.md says what that means."""
import re, shutil, sys
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

BUNDLE = Path(REF_DIR)
COURSE = Path(sys.argv[1])
OUT = COURSE / 'lessons' / 'renders'
SKIP_SUFFIX = {'.png', '.rgba', '.raw', '.err', '.pyc', '.spv', '.o'}
# The style-4 trace files are the maintainer's: variants.py holds lines of the answer, traces.cpp and traces.out check
# the page against the answer and lesson.md (maintainer/tools/traces.py). They never go to the learner, in any lesson.
NEVER_SHIP = {'traces.cpp', 'variants.py', 'traces.out'}
# The last line sh2py writes into every .py it converts (the retired sh2py.py's STAMP; not imported: the reference folder's tools do
# not depend on maintainer/tools). A maintainer's line, and false after any edit: it never goes to the learner.
SH2PY_STAMP = '# sh2py: sha1 of the text above, so a rerun knows this file is unchanged: '
# The last sentence of the docstring sh2py writes (the retired sh2py.py's CONVERTED_BY): false for a learner, who has no
# script of the same name. sh2py's selftest holds both copies equal (TR3 S1, G2).
SH2PY_SENTENCE = 'Converted by sh2py.py from the script of the same name.'
# the sentence as the docstring's end, wrapped or not, with the whitespace before it
SH2PY_SENTENCE_RE = re.compile(r'\s*' + r'\s+'.join(map(re.escape, SH2PY_SENTENCE.split())) + r'(?=\s*""")')


def _spellings(folder):
    """A folder as a run may print it: forward slashes, backslashes, doubled backslashes (a repr), any drive case."""
    back = folder.replace('/', '\\')
    return '(?i:' + '|'.join(re.escape(s) for s in sorted({folder, back, back.replace('\\', '\\\\')}, key=len, reverse=True)) + ')'


def unrepo(text):
    """The repo's folders, as the maintainer's sources and runs name them, become the names the course explains
    (lessons/renders/README.md): MAINTAINERS for reference/, SCRATCH for the scratch folder, and <your course folder>.
    The sources name them through frgpaths (Python), FRGP_REPO (C++) or as repo-relative text (comments, kept outputs);
    a fresh run prints the real paths. The shipped text is the same as before the move to repo-relative paths."""
    text = re.sub(r'^from frgpaths import [^\n]*\n', '', text, flags=re.M)
    # Python: an f-string that starts with a folder, or the folder's name alone
    for name, word in (('REF_DIR', 'MAINTAINERS'), ('COURSE_DIR', '<your course folder>')):
        # the f stays when the string has another placeholder ({x} after the folder), else it would read as text
        text = re.sub(r"\b([rR]?f)(['\"])\{" + name + r"\}([^'\"\n]*)",
                      lambda m: ('f' if '{' in m.group(3) else '') + m.group(2) + word + m.group(3), text)
        text = re.sub(r"(?<![\w'\"{])" + name + r"\b", "'" + word + "'", text)
    text = re.sub(r"\b[rR]?f(['\"])\{SCRATCH_DIR\}[A-Za-z0-9_./-]*", r'\1SCRATCH', text)
    text = re.sub(r"(?<![\w'\"{])SCRATCH_DIR\b", "'SCRATCH'", text)
    # C++: FRGP_REPO "/reference/..." and an include relative to the header
    text = re.sub(r'FRGP_REPO "/reference(?=[/"])', '"MAINTAINERS', text)
    text = re.sub(r'FRGP_REPO "/work/scratch[A-Za-z0-9_./-]*', '"SCRATCH', text)
    text = re.sub(r'"(?:\.\./)+course/', '"<your course folder>/', text)
    # real paths in a fresh run's output; cl's backslash scratch paths keep their last part, so the backslashes a page
    # cites stay visible (shortcut: a path with a space is cut at the space; none has one so far)
    text = re.sub(_spellings(SCRATCH_DIR) + r'((?:\\+[^\s\\]+)+)',
                  lambda m: 'SCRATCH\\' + re.split(r'\\+', m.group(1))[-1], text)
    text = re.sub(_spellings(SCRATCH_DIR) + r'(/[A-Za-z0-9_./-]*)?', 'SCRATCH', text)
    text = re.sub(_spellings(COURSE_DIR) + r'(?![\w-])', '<your course folder>', text)
    text = re.sub(_spellings(REF_DIR) + r'(?![\w-])', 'MAINTAINERS', text)
    # repo-relative text (comments, docstrings, kept outputs): work/scratch and reference/ name these folders there;
    # no render source names them otherwise (checked 19 December 2026)
    text = re.sub(r'(?<![\w/.-])work/scratch((?:\\[^\s\\]+)+)', lambda m: 'SCRATCH\\' + m.group(1).rsplit('\\', 1)[1], text)
    text = re.sub(r'(?<![\w/.-])work/scratch(/[A-Za-z0-9_./-]*)?', 'SCRATCH', text)
    text = re.sub(r'(?<![\w/.<-])reference(?=/)', 'MAINTAINERS', text)
    return text


def rewrite(text, name, lesson):
    if name.endswith('.py'):   # sh2py's trailer stays in the bundle copy (drop_stale reads it; TR2-RECHECK NEW-S2)
        text = re.sub(r'^' + re.escape(SH2PY_STAMP) + r'.*\n?\Z', '', text, flags=re.M)
        text = SH2PY_SENTENCE_RE.sub('', text)
    text = unrepo(text)
    # A Windows run's temp and profile paths name the maintainer's account (10/mutations-apply.out, 4 December): the
    # learner's own are %TEMP% and %USERPROFILE%. Any separator run (\, \\ in a repr, /); "you" is a page's placeholder.
    sep = r'(?:\\+|/)'
    text = re.sub(r'\b[A-Za-z]:' + sep + r'Users' + sep + r'(?!you\b)[^\\/\s\'"]+' + sep + r'AppData' + sep + r'Local' + sep
                  + r'Temp\b', '%TEMP%', text, flags=re.I)
    text = re.sub(r'\b[A-Za-z]:' + sep + r'Users' + sep + r'(?!you\b)[^\\/\s\'"]+(?=' + sep + r'|\b)', '%USERPROFILE%', text,
                  flags=re.I)
    if name.endswith('.sh'):
        text = re.sub(r'\$D/\.\./\.\./(\d+)/answer/', r'${MAINTAINERS}/lessons/\1/answer/', text)
        text = text.replace('$D/../answer/', '${MAINTAINERS}/lessons/' + lesson + '/answer/')
        text = re.sub(r'\$D/\.\./\.\./(\d+)/renders/', r'$D/../\1/', text)
        text = text.replace('MAINTAINERS', '${MAINTAINERS}')
    # A shipped script or program that needs the maintainers' files says so in its first lines (12 November).
    note = None
    if name.endswith('.sh') and '${MAINTAINERS}' in text:
        note = "# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md."
    elif name.endswith('.py') and 'MAINTAINERS' in text:
        note = "# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md."
    elif name.endswith(('.cpp', '.hpp')) and 'MAINTAINERS' in text:
        note = "// Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md."
    if note:
        lines = text.split('\n')
        at = 1 if lines and lines[0].startswith('#!') else 0
        text = '\n'.join(lines[:at] + [note] + lines[at:])
    return text


def noship(src):
    """The names a lesson keeps out of the learner's copy: renders/.noship, one path relative to renders/ per line."""
    f = src / '.noship'
    return {l.strip() for l in f.read_text().splitlines() if l.strip() and not l.startswith('#')} if f.exists() else set()


def ship_lesson(src, lesson):
    """Ships one lesson's renders/ to OUT/lesson, replacing what was there, so a file gone from the bundle goes from
    the course too. Returns the number of files shipped."""
    out = OUT / lesson
    if out.exists():
        shutil.rmtree(out)
    keep_out = noship(src)
    files = [f for f in sorted(src.rglob('*')) if not (f.is_dir() or f.suffix in SKIP_SUFFIX or '__pycache__' in f.parts
             or f.name == '.noship' or f.name in NEVER_SHIP or f.relative_to(src).as_posix() in keep_out)]
    texts = {}
    for f in files:
        if f.suffix != '.bin':
            try:
                texts[f] = f.read_text()
            except UnicodeDecodeError:
                pass                                       # a binary file of some other kind: not shipped
    # A .bin is a measurement's input (Lesson 95's floor.bin): shipped when a shipped text file names it, so the
    # make.sh that reads it runs in the course too (22 November).
    named = {f for f in files if f.suffix == '.bin'
             and any(re.search(r'(?<![\w.])' + re.escape(f.name) + r'(?![\w])', x) for x in texts.values())}
    shipped = 0
    for f in files:
        rel = f.relative_to(src)
        dest = out / rel
        if f in named:
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(f, dest)
            shipped += 1
            continue
        if f not in texts:
            continue
        dest.parent.mkdir(parents=True, exist_ok=True)
        text = rewrite(texts[f], f.name, lesson)
        # A script that reads a file kept out of the copy says so in its first lines, naming the files (12 November).
        if f.suffix in ('.sh', '.py'):
            code = '\n'.join(l for l in text.split('\n') if not l.lstrip().startswith('#'))
            held = sorted(k for k in keep_out if re.search(r'(?<![\w.])' + re.escape(k) + r'(?![\w])', code)
                          or (f.suffix == '.sh' and k.endswith('.frag')       # a shell loop names shaders by stem
                              and re.search(r'(?<![\w.$/-])' + re.escape(k[:-5]) + r'(?![\w.(])', code)))
            if held and 'not in your copy' not in '\n'.join(text.split('\n')[:8]):   # unless it says so already
                one = len(held) == 1
                outs = [o for o in (f.stem + '.out', 'make.out' if f.name == 'make.sh' else None)
                        if o and (src / o).exists() and o not in keep_out]
                note = ('# Reads ' + ', '.join(held) + ", the maintainer's, which " + ('holds' if one else 'hold') +
                        " lines of the lesson's answer and " + ('is' if one else 'are') +
                        ' not in your copy: this script does not run as it is.' +
                        (' What it printed is ' + outs[0] + ', beside it.' if outs else ''))
                lines = text.split('\n')
                at = 1 if lines and lines[0].startswith('#!') else 0
                text = '\n'.join(lines[:at] + [note] + lines[at:])
        dest.write_text(text)
        if f.name.endswith('.sh'):
            dest.chmod(0o755)
        shipped += 1
    return shipped


def main():
    if OUT.exists():
        shutil.rmtree(OUT)
    shipped = 0
    for src in sorted((BUNDLE / 'lessons').glob('*/renders')):
        shipped += ship_lesson(src, src.parent.name)
    (OUT / 'README.md').write_text(README)
    print(f'  renders shipped: {shipped} files in {len(list(OUT.iterdir())) - 1} lessons')


README = """# lessons/renders/

What each lesson page measured, and how: the folder `NN/` holds what Lesson NN's measuring programs printed, and most
of the programs and scripts that ran them. A page that says "`renders/make.out`" means `renders/NN/make.out` here.

- `make.out` is what the lesson's measuring program printed, exactly; `words.out` holds the specification's words for
  every validation message it saw.
- `mutations.py` and `mutations.out`: the reference engine's code for the lesson changed one way at a time, and which
  tests caught each change.
- `variants/*.patch`, written by `make_variants.py`, and `appvariants.out`: an app lesson's reference app changed one
  way at a time, and what each run of it said.

`mutations.py`, `make_variants.py` and the patches hold lines of the lesson's answer: each change is written as the
line it replaces. Open them after you have written the lesson, not before.

Every lesson was redone on Windows (3 to 19 December 2026) and measured there, by Python scripts.

Not here: the files that check a page against the lesson's answer (`traces.cpp`, `variants.py`, and what they
printed, `traces.out`). Some lessons also keep out a program, script or shader that holds the answer, or reads the
maintainer's answer or shaders (`mutations.py` is the one such script kept here, to be read); what was measured with
it is in an `.out` here, and that is what the page links.

These ran in the course maintainers' folder, against the reference engine and the reference apps, which are not part
of the course: in the scripts, `${MAINTAINERS}` and `MAINTAINERS` stand for that folder, and `SCRATCH` for the
maintainer's scratch folder, where some of them kept their working files. They are here to be read:
every number a page quotes from a file here can be traced to the line that printed it. A script that needs that folder, or reads a
file of the maintainer's that is not here, says so in its first lines.
"""

if __name__ == '__main__':
    main()
