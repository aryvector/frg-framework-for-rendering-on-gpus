kind: debug
title: A region split across command buffers
whose: a colleague's label check

A colleague's `Labels.hpp` checks debug labels for a crash report, as Lesson 108's `QueueLabels` does: an end with no
region open is a mistake, and what is open is where the queue is. `main.cpp` submits the three command buffers of
Lesson 108's labels figure to one queue, a region begun in one and ended in the next, then a fourth that ends a region
with none open. It
needs no engine. Fix `Labels.hpp`; leave `main.cpp` as it is.

@output
The first and the fourth are judged right. The second's end of "shadows" is called a mistake, and "frame" is lost from
where the queue is; the third's two ends are both called mistakes.

@hint1
Lesson 108, Step 3: over what does the specification say begins and ends must balance: a command buffer, or a queue?

@hint2
"When viewed from the linear series of submissions to a single queue, the calls ... must be matched and balanced": a
region may begin in one command buffer and end in a later one. The colleague keeps a fresh list of open regions for each
command buffer, so an end in the next one finds nothing open, and what the previous one left open is forgotten. One
list for the queue, kept from one submission to the next, is what the rule describes.

@answer
```
    int Submit(const std::vector<Event>& events)
    {
        int wrong = 0;
        for (const Event& e : events)   // one stack for the queue: a region may end in a later command buffer
        {
            if (e.begin) open_.push_back(e.name);
            else if (open_.empty()) ++wrong;
            else open_.pop_back();
        }
        return wrong;
    }
```

All four are judged right, and the fourth's end is still the one mistake.
