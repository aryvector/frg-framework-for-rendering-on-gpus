kind: test
title: Their stage check looks the wrong way
whose: a colleague's code

A colleague's version of Lesson 17's `ValidateStageInterface`, `QuickInterface` in `theirs/QuickInterface.hpp`, takes
the same two reflections, and all three of their tests pass. In use, a fragment shader that reads an input no vertex
shader writes gets through it with no message, while a vertex shader with a spare output it does not need is
reported as a problem.

It builds on your Lesson 17, so FixIt runs it only once `TestEngine 17` has passed. Do not fix their function. Write
**one test** in `MyTest.cpp` that proves the bug: it must fail on their `QuickInterface` and pass on your
`FRG::Shaders::ValidateStageInterface`. FixIt builds the tests twice, once against each, and passes when yours tells them apart.
As shipped, `MyTest.cpp` checks nothing useful, so it passes on both:

@output
A test that fails on both is not proof of their bug either: it checks something your function is right not to do.

@hint1
Lesson 17, Step 15 says which stage's variables drive the loop, and why. Read the loop in `QuickInterface`: whose list
does it walk? Then look at their tests: in which of them does one side have a location the other does not?

@hint2
They walk the producer's outputs and look each one up among the consumer's inputs. So an input with no output at its
location is never looked at, and an output with no input is reported, which is legal. In every one of their tests both
sides have the same locations, where the two directions give the same answer. Give the vertex stage a spare output
and the fragment stage an input nothing writes.

@answer
```
TEST("an input nothing writes is reported, and an output nothing reads is not")
{
    ReflectionResult vertex, fragment;
    vertex.outputs = {ReflectedIoVariable{0u, 4u, "colour"}, ReflectedIoVariable{3u, 4u, "spare"}};
    fragment.inputs = {ReflectedIoVariable{0u, 4u, "colour"}, ReflectedIoVariable{1u, 2u, "uv"}};
    const auto problems = CheckStages(vertex, fragment);
    CHECK(problems.size() == 1u);                                              // uv, and only uv
    CHECK(!problems.empty() && problems[0].find("location 1") != std::string::npos);
}
```

On their code it gets one problem, but the wrong one: location 3, the spare output. On yours it gets exactly one, for
location 1. Checking both that there is one problem and which location it names is what makes the test fail on theirs:
a test that only asked for "not empty" would pass on both.
