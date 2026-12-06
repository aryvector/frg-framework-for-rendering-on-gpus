# NOTEBOOK

The harder problems keep saying "write this down". Some of that work goes here.

Your notes on each lesson go in a paper notebook, not here: [How to take notes](../docs/NOTES.html)
gives the template and says what goes in each slot. Questions about a passage of the course are asked on the
page itself, with highlight-and-ask; [My questions](../docs/QUESTIONS.html) lists them all. This folder keeps
the written work that is better as files: measurements, FixIt decisions, review findings, and the notes the
course pages save for you.

The point is not neatness. It is that a measurement you did not record becomes
a vague memory within a week, and a prediction you did not write before
measuring always feels like it was roughly right afterwards.

## Layout

```
NOTEBOOK/
  annotations/   your highlights, questions and answers, one file per page:
                 written by the course pages; do not edit by hand
  maths/         one file per maths day
  measurements/  numbers, with the command that produced them
  fixit-<id>.md  what you decided after a FixIt, and why (FixIt names the file)
  review-log.md  findings from Review.bat you disagreed with, and why
```

## Measurements

Keep these separate from the prose, because you will want to compare them
later and grep them. One line per measurement:

```
2026-01-14  lit sphere, 1920x1080, 200 frames    14.2 ms/frame
            shadertool --file sphere.frag --headless --frames 200
2026-01-14  same, specular removed                13.9 ms/frame
```

Two rules. Record the command, not just the number. And record the ones that
showed **no difference** — those are the entries worth rereading, because they
are the optimisations you would otherwise try again.

## What not to do

Do not write this up neatly afterwards. A notebook rewritten for tidiness has
had the useful parts removed — the wrong guess, the abandoned approach, the
thing that took two hours and turned out to be a typo. Those are the entries
that teach.
