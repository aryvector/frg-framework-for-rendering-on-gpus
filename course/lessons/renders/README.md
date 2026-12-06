# lessons/renders/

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

A lesson redone on Windows (from 3 December 2026) was measured there by Python scripts; a lesson not yet redone still
holds the `.sh` scripts that measured it on Linux, until its turn comes.

Not here: the files that check a page against the lesson's answer (`traces.cpp`, `variants.py`, and what they
printed, `traces.out`). Some lessons also keep out a program, script or shader that holds the answer, or reads the
maintainer's answer or shaders (`mutations.py` is the one such script kept here, to be read); what was measured with
it is in an `.out` here, and that is what the page links.

These ran in the course maintainers' folder, against the reference engine and the reference apps, which are not part
of the course: in the scripts, `${MAINTAINERS}` and `MAINTAINERS` stand for that folder, and `SCRATCH` for the
maintainer's scratch folder, where some of them kept their working files. They are here to be read:
every number a page quotes from a file here can be traced to the line that printed it. A script that needs that folder, or reads a
file of the maintainer's that is not here, says so in its first lines.
