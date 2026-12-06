kind: debug
title: Half of what the shader printed
whose: a colleague's printf reader

A colleague's `Printf.hpp` reads the words a shader printed out of the layer's debug printf message, as Lesson 109's
`PrintfText` does. `main.cpp` gives it two messages in the form layer 1.3.275 wrote in Lesson 109, for what
invocations 0 and 3 printed there, a third in that form, and a fourth in which the shader itself printed a bar, `a | b`.
It needs no engine. Fix `Printf.hpp`; leave `main.cpp` as it is.

@output
The first three are read right. Of the fourth, only `b` comes back: the shader printed `a | b`.

@hint1
Lesson 109, Step 9: which bar does `PrintfText` start from, and why not the last one in the message?

@hint2
The message is the layer's text, then the shader's: "... | MessageID = 0x76589099 | vkQueueSubmit():  a | b". The
colleague starts after the last "| ", which is the shader's own when it printed one. The layer's last bar is the one
after the message ID: find "MessageID = " first, and the first "| " after it.

@answer
```
    const size_t id = message.find("MessageID = ");   // the shader's words follow the bar after the ID
    if (id == std::string_view::npos) return {};
    const size_t bar = message.find("| ", id);
    if (bar == std::string_view::npos) return {};
```

All four are read right. Lesson 109's test checks the same case: a message whose printed text holds a bar.
