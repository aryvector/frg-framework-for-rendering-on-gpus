kind: debug
title: Half of what the shader printed
whose: a colleague's printf reader

A colleague's `Printf.hpp` reads the words a shader printed out of the layer's debug printf message, as Lesson 109's
`PrintfText` does. `main.cpp` gives it two messages in the form layer 1.4.357 wrote in Lesson 109, for what invocations
0 and 3 printed there, a third in that form, and a fourth whose printed words run over two lines, `light 7` and `of 9`.
Each line break shows as `\n` in the output. It needs no engine. Fix `Printf.hpp`; leave `main.cpp` as it is.

@output
The first three are read right. Of the fourth, only `of 9` comes back: the shader printed `light 7\nof 9`.

@hint1
Lesson 109, Step 9: after what does `PrintfText` start, and why not after the last line break?

@hint2
The message is the layer's line, then the shader's words: "vkQueueSubmit(): pSubmits[0] DebugPrintf:\nlight 7\nof 9".
The colleague starts after the last line break, which is the shader's own when it printed two lines. The layer's line
ends at the first one, after "DebugPrintf:": find "DebugPrintf:\n" and take everything after it.

@answer
```
    const size_t header = message.find("DebugPrintf:\n");   // the shader's words follow this line, all of them
    if (header == std::string_view::npos) return {};
    return std::string(message.substr(header + 13u));
```

All four are read right. Lesson 109's test checks the same case: a print of two lines, `a | b` and `c`.
