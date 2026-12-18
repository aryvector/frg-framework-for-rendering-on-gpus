# How to take notes

## Why

When you are stuck, look things up in this order: your notebook first, then your own code, then the course.

The notebook comes first because it is the fastest. One page per lesson, in your own words, is quicker to scan than a
lesson of 10,000 words. Your code comes next, because it is what you actually built. The course comes last, for when
the first two do not answer the question.

That order only works if every page of the notebook has the same shape. Then you know where to look on any page
without reading it. The template below is that shape. It follows the lesson's own parts, in the same order, so filling
it in is part of reading the lesson, not extra work after it.

A note is proof that you understood, not a copy of the lesson. If a line could be pasted from the page, it is the wrong
line. Write why something is done, in your words. The code is already in your repo; the notebook does not need it.

## The template

Write this at the top of a new page for every lesson. Use a pen and a paper notebook.

```
L57 · <title> · <date>

-- while reading --
PROBLEM   what is broken or missing (2 lines)
WHERE     files:  path(s) I create or edit
          why:    reason the code lives there
          uses:   L06, L58 (older lessons needed)
STEPS     1. job -> idea: 'X because Y'
          2. ...
TRIPPED   mistake -> fix
Q         Q1 ...   A: ...  (circle if open)
RESULT    tests pass? number I measured

-- lesson closed, from memory --
SKETCH    [ one drawing, redrawn from memory ]
IDEA      3 sentences, my words
NEXT      where this gets used later
```

The top block is filled in while you read. The bottom block is filled in after you close the lesson. The next sections
say what goes in each slot, and why the two blocks are written at different times.

## Which lesson part fills which slot

Lessons have the same parts in the same order, so each slot has one place it comes from. A few differ: Lessons 01, 02
and 05 have no warm-up; Lesson 109 has no "Where the code goes", and its build is Part 2; Lesson 37 builds in two
parts, 3 and 4, and both fill STEPS.

| Slot | Filled from | Rule |
|---|---|---|
| PROBLEM | Part 1 · The problem | 2 lines, own words |
| WHERE | Part 2 · Where the code goes | files, why there, older lessons used |
| STEPS | every step: Part 1's background steps, then Part 3 · Build it (or Work it out, or Write the tests), and "Your turn" where a lesson has one. In Lessons 01 to 141: from a step's opening lines (what it is for) and, in a build step, "The contract"; from Lesson 142 on: from "The job" and "The idea" | one line per step, in the form `job -> X because Y`; never copy the trace, "What to write" or the pseudocode, the code is in the repo |
| TRIPPED | anything that went wrong while building | the mistake, then the fix |
| Q | questions as they come up | see "Questions" below |
| RESULT | Run the tests, Run it, Run the checks, or Run the judge | pass or fail, plus any number you measured |
| SKETCH | the lesson's main diagram, or the file layout | drawn with the lesson closed |
| IDEA | the whole lesson | 3 sentences, lesson closed |
| NEXT | Where this shows up next | 1 line |

"Warm-up", "Before you start" and "Going deeper" get no slot. The warm-up is practice on the lesson before, and "Before you
start" shows what you will have at the end; neither teaches the new idea. "Going deeper" is optional reading. If something in
it matters to you, it goes under Q.

Part 1 is more than the problem. Its steps, marked "background", teach the ideas the build needs, and they count as
steps: each gets its line under STEPS, like a build step. PROBLEM is only the two lines of what goes wrong without
them.

A STEPS line is short on purpose. For example, for a step that adds a barrier:
`wait for the tile -> barrier(), because an invocation must not read an entry another invocation of its group has not
written yet`. The job is on the left. The reason is on the right. If you cannot write the reason, you have found a
question: put it under Q.

## During and after

The top block is written while you read. Fill each slot as you finish the part it comes from.

The bottom block is written with the lesson closed. Close the page first, then draw the sketch, write the idea and say
where it is used next. This is the slow part, and it is the part that makes you remember. Writing from memory shows you
what you actually kept. Rereading only shows you what you recognise.

Then open the lesson again. Correct the bottom block in a different colour of pen. The corrections are the things you
have not learned yet. Next time you open that page, the second colour tells you where to look first.

## Questions

A small question goes straight into the notebook, under Q. Number it (Q1, Q2) and write the answer next to it when you
have one. Circle it while it is still open, so open questions stand out when you flip through.

A question about one exact passage of the course goes on the page itself, with highlight-and-ask (the next section).
The course saves the passage, your question and the answer. In the notebook, write only the question's id and a
one-line answer, for example `L57-Q3  barrier() waits for every invocation in the group, not the whole dispatch`. The id is
shown on the page next to the question.

Every question you asked on a page is listed on [My questions](QUESTIONS.html), with a link back to its passage.

## How to use highlight-and-ask

Highlight-and-ask works when the course is opened with OpenCourse, because the course server saves your notes. A page
opened straight from its file shows no highlights.

1. Select some text inside one paragraph, list item, table cell or code block. An **Ask** button appears next to it.
2. Press **Ask**, type your question and press **Save**. The text is now marked, and the mark keeps its place when you
   reload the page.
3. Press the mark to open it. Press **Copy for AI**. This copies the lesson and step, the whole paragraph, the text you
   marked and your question, ready to paste into an AI chat.
4. Paste the answer you get back into the answer box, and press **Save**. The mark changes colour: answered marks look
   different from open ones.
5. Write the id and a one-line answer in your notebook, under Q.

The notes are saved as files in `NOTEBOOK/annotations/`, one file per page. They stay there when you stop and restart
the course server. Do not edit them by hand. If a lesson changes and a marked passage is gone, the note is not lost: it
is listed in a box at the top of the page, "Notes that lost their place", and still works there.
