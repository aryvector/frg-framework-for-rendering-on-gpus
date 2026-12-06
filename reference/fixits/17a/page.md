kind: debug
title: Four letters, and one id too many
whose: a colleague's code

A colleague's reader for OpEntryPoint, `ReadEntryPoint` in `EntryPoint.hpp`, returns a shader's entry-point name and
the ids of its interface variables. They say it is tested on every shader they have. `main.cpp` reads two
OpEntryPoint instructions: the compute shader's from Lesson 17, word for word, and a fragment shader's whose entry
point is called "lit". It needs nothing from your engine. Fix `EntryPoint.hpp`; leave `main.cpp` as it is.

@output
One shader is read right and the other gets an id that is not in it: `%0`, which is never a valid id in SPIR-V.

@hint1
Lesson 17, Step 4 says where the next operand starts after a string. Lay out the compute shader's words for "main" by
hand, byte by byte, and follow `ReadString` through them: which word is `at` pointing at when it returns?

@hint2
"main" is four letters, so it fills its first word exactly, and its 0 byte is the first byte of a word of its own.
`ReadString` finds that 0 at `byte == 0` and, because of `if (byte > 0)`, does not move `at` past the word. The loop
that reads the ids then starts at the word of zeros and reads it as an id. "lit" passes because its 0 is the fourth
byte of a word that also holds letters. Every name whose length is a multiple of four breaks it, and "main", the name
almost every shader has, is one.

@answer
Move past the word that holds the 0 byte, whichever byte of it the 0 is:

```
            if (c == '\0')
            {
                ++at;                    // the word holding the 0 is the name's last, whichever byte the 0 is in
                return text;
            }
```

That is Lesson 17's rule, `++at` on the 0 byte. The colleague's condition covers a 0 that shares a word with letters,
and nothing else; any shader named "main" shows the other case at once.
