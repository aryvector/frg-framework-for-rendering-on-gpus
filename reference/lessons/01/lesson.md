lesson: 1
title: UniqueHandle — owning a Vulkan handle
emoji: 🔐
kind: Engine
time: about two hours, in one or two sittings. The end of Step 7 is a good place to stop: after it come the two moves, then Reset and Swap.
shape: 4

# Before you start

@outcome
One small class, `FRG::Core::UniqueHandle`. It holds one Vulkan handle and destroys it exactly once. Nearly every later
object in FRG is built from it.

**Time:** about two hours, in one or two sittings. The end of Step 7 is a good place to stop: after it come the two
moves, then `Reset` and `Swap`.

@figure route

@labels

# Part 1 · The problem

## Step 1 · A class that cleans up, and how a copy breaks it {background}

You have probably written a class like this one. It opens a file, and closes it again so you never have to remember:

```
class LogFile {
    std::FILE* f_;
public:
    explicit LogFile(const char* path) : f_(std::fopen(path, "w")) {}
    ~LogFile() { if (f_) std::fclose(f_); }      // closed for you, always
};
```

Leave the scope any way you like (the end of the block, a `return`, an exception that is caught) and the file is closed.

Now copy one:

```
{
    LogFile a{"a.log"};
    LogFile b = a;      // the compiler copies f_: two objects, one file
}                       // b closes the file. Then a closes it again.
```

Follow it with numbers. Say `fopen` returned the address `0x5000`.

| Moment | `a.f_` | `b.f_` | The real file |
|---|---|---|---|
| after `LogFile a{"a.log"}` | `0x5000` | | open |
| after `LogFile b = a` | `0x5000` | `0x5000` | open, and still only one file |
| the scope ends, `b` is destroyed | `0x5000` | gone | closed |
| the scope ends, `a` is destroyed | gone | gone | closed a second time |

Closing a file twice is *undefined behaviour*: C++ makes no promise about what happens next. It may do nothing, crash at once, or
crash much later in code that has nothing to do with files.

You rarely write `b = a` yourself. C++ copies for you: when a `std::vector<LogFile>` runs out of room, it copies every
element into a bigger block and destroys the old ones. Nobody wrote "close this twice".

So a class that cleans up has to answer one question: what happens to the thing I hold when I am copied? There are
three answers that make sense.

| Answer | How it works | What it costs |
|---|---|---|
| Share it | count the holders, clean up when the last one goes (`std::shared_ptr`) | a counter, and you can no longer say when the clean-up happens |
| Duplicate it | a copy makes a second, separate thing (`std::vector`) | for 64 MB of data, every copy is another 64 MB |
| Hand it over | one holder at a time; it cannot be copied, only handed on, and the old holder is left with nothing (`std::unique_ptr`) | almost nothing at run time |

This lesson builds the third answer, for Vulkan.

## Step 2 · A Vulkan handle is a ticket {background}

**What it is for.** Vulkan is the interface your program uses to talk to the graphics card. Suppose you want a place on
the graphics card to keep data. Vulkan calls it a *buffer* ([Lesson 11](lesson:11) shows that its memory is a separate
thing you attach to it). Vulkan does not give you the buffer. It gives you a {{handle|handle|handles|A number that names an object the driver keeps in its own memory; copying the number does not copy the object.}}:
a number that names the buffer, of the type `VkBuffer`. Every later call ("fill this buffer", "draw from this buffer")
takes that number.

**Where it sits.** The real buffer is kept by the *driver*: the graphics card maker's software, which nearly every
Vulkan call ends up in. Your program only ever holds the number, like a cloakroom ticket: the coat stays behind the
counter.

@figure ticket

**One handle, by numbers.** Say the driver hands back 7.

| You write | Your variables | What the driver has for 7 |
|---|---|---|
| create a buffer, keep the handle in `a` | `a` is 7 | a buffer, alive |
| `VkBuffer b = a;` | `a` is 7, `b` is 7 | still one buffer |
| destroy `a` | `a` is 7, `b` is 7 | nothing: the buffer is gone |
| destroy `b` | `a` is 7, `b` is 7 | 7 is destroyed again: undefined behaviour |
| or: destroy neither | `a` is 7, `b` is 7 | the buffer stays alive for good: a *leak* |

The table holds the two facts this lesson exists for: **copying a handle copies the ticket, not the object**, and
**nothing keeps count**. A third: **each kind of handle has its own destroy function** (`vkDestroyBuffer` for a buffer),
and many of them need to be told more. `vkDestroyBuffer` must be given the *device* the buffer came from: Vulkan's object for the graphics card in use.
([Lesson 06](lesson:6) chooses one and [Lesson 10](lesson:10) creates it.)

It is Step 1's bug again, with a number in place of the file. Here it is in the vector that grows:

@figure copy

The tests in this lesson use plain `int`s as handles, so you can follow each one by name: handle 7, handle 42.

@details Deeper: the rule a leak breaks, and handles you never destroy
The *instance* is your program's connection to Vulkan, made first and destroyed last (Lesson 05). Destroying the
device or the instance while objects made from it are still alive breaks a rule of the Vulkan specification:
`VUID-vkDestroyDevice-device-05137` and `VUID-vkDestroyInstance-instance-00629`. A VUID is the specification's name for
one rule (Lesson 03). The validation layer, a checking layer Vulkan can load between your program and the driver,
reports each broken rule by its VUID (Lesson 05 introduces it, Lesson 10 connects it).

A few handles, such as `VkPhysicalDevice` and `VkQueue`, are never destroyed by you at all.
@end

## Step 3 · The map: one owner, two states {background}

The fix is `LogFile`'s idea: put the handle inside an object whose destructor destroys it. Four words, one at a time.

An **owner** is the one piece of code responsible for destroying a handle. This lesson's rule: every handle has exactly
one owner.

A **wrapper** is a small object that *is* the owner. It holds the handle, and its destructor destroys it. `LogFile` was
a wrapper around a file.

A **deleter** is how the wrapper is told what "destroy" means. The wrapper cannot know every kind of handle, so beside
the handle it stores something it can call, as `deleter(handle)`. For a buffer, the deleter calls `vkDestroyBuffer` and
remembers the device. The deleter in the tests only counts how many times it was called, and that count is how the
tests see what your code did.

A wrapper that holds no handle is **empty**. Its destructor must do nothing.

Step 1's "hand it over" leaves the old holder with nothing, so a wrapper that has handed its handle on is empty:
an everyday state, not an error. A wrapper is always in one of two states:

@figure states

| Step | You write | What it does to the two states |
|---|---|---|
| 5 | the constructor and the destructor | into Owning, and how every wrapper ends |
| 6 | `Get`, `operator bool` | none: they only look |
| 7 | `Release` | Owning to Empty, with nothing destroyed |
| 9 | the move constructor | out of one wrapper, into a new one |
| 10 | move assignment | the same, into a wrapper that already owns |
| 11 | `Reset` | trade the handle for a new one, or for nothing |
| 12 | `Swap` | two wrappers trade |

And copying? The class forbids it with `= delete`, already written for you: copying one wrapper into another does not
compile. Step 1's bug becomes a compiler error.

# Part 2 · Where the code goes

## Step 4 · Template code lives in the header {background}

`UniqueHandle` is a *class template*: a pattern with two blanks, the handle's type and the deleter's type. A pattern is
not code yet. The compiler writes a real class from it when a file fills the blanks, and it writes it inside that file.
The tests fill them as `UniqueHandle<int, CountingDeleter>`: handles are `int`s, and the deleter is one that counts.

So the compiler needs the function bodies in the file that fills the blanks, and the test file only sees what it
includes: the header.

@figure units

The bodies go in `frg/include/Core/UniqueHandle.hpp`, below the line `// YOUR IMPLEMENTATION GOES HERE.` and above the
closing `} // namespace FRG::Core`. There is no `.cpp` for this lesson.

The class is already declared there. Read it now: each function with something to get right has a comment headed "What must hold". Nine bodies
are left to write (the default constructor is already done: it is `= default`, and the `{}` after `handle_` and
`deleter_` is what makes a new wrapper empty). A body written outside its class has this shape, where the first line
names the two blanks:

```
template <typename HandleT, typename DeleterT>
ReturnType UniqueHandle<HandleT, DeleterT>::FunctionName(parameters) qualifiers
{
    // body
}
```

- **Repeat** `const` and `noexcept` exactly as declared.
- **Do not repeat** `explicit`, `[[nodiscard]]`, or a default argument such as `= HandleT{}`.

Run `TestEngine.bat 1` from the `frg` folder before writing anything. Every test runs on its own, so the one that needs none of your
code already passes, and each of the others names the first function it is waiting for:

@terminal sim/step-0.txt 4-30

After the results comes the list of everything still to write. That is your checklist. {os|(The test lines need Visual Studio's compiler, `cl`. `TestEngine.bat` finds it itself: its helper `FindCompiler.bat` takes the `cl` already on PATH, or else asks the Visual Studio Installer where Visual Studio is and sets `cl` up from there. With no `cl` found, it stops and says how to install it.)|(The test lines need a C++ compiler. `TestEngine.sh` takes `g++`, or the one named in the variable `CXX`. With none found, it stops and says how to install it.)}

@terminal sim/step-0.txt 33-48

@details Deeper: what the compiler says when a definition does not match
MSVC 19.51 (Visual Studio 2026) says:

- A `.cpp` left behind beside the header defines each function a second time, and the compiler stops with
  `error C2995: ... function template has already been defined`.
- `const` left out: `error C2244: ... unable to match function definition to an existing declaration`.
- `noexcept` left out: `error C2382: ... redefinition; different exception specifications`.
- `explicit` written again: `error C2178: '{ctor}' cannot be declared with 'explicit' specifier`.
- A default argument written again: `error C5037: ... an out-of-line definition of a member of a class template cannot
  have default arguments`.
- `[[nodiscard]]` written again is allowed, and pointless.

This rule about headers is for templates and `constexpr`
functions only: from Lesson 05 on most functions are ordinary ones, and those go in `frg/src`.
@end

# Part 3 · Build it, one function at a time

## Step 5 · The owning constructor and the destructor {quick sim=5} `explicit UniqueHandle(HandleT handle, DeleterT deleter) noexcept;   ~UniqueHandle() noexcept;`

The constructor is the moment a raw handle gets an owner. The destructor is the moment that owner ends and takes the
handle with it.

One new thing: the **empty value**, written `HandleT{}`. It means "no handle" for whatever type fills the blank: `0` for
the tests' `int`, `VK_NULL_HANDLE` for a Vulkan handle. The template cannot write either of those itself, because it
does not know which type it holds. `HandleT{}` works for both.

`Handle` is the tests' short name for `UniqueHandle<int, CountingDeleter>`, a wrapper whose handles are plain numbers.
Every example from here on uses it.

```
int count = 0;
CountingDeleter counting{&count};   // each call of counting adds 1 to count
{
    Handle h{42, counting};         // h: [handle 42, deleter counting]     count 0
}                                   // h's scope ends: counting(42)         count 1
```

**The contract.** The constructor keeps the handle and the deleter, and destroys nothing. The destructor calls the
deleter with the handle, once, and only if a handle is held.

Two more cases:

| The wrapper | Count while it lives | Count after its scope ends | Why |
|---|---|---|---|
| `Handle h;` | 0 | 0 | empty from the start: nothing to destroy |
| `Handle h{0, counting};` | 0 | 0 | 0 is the empty value. A working deleter with nothing to destroy must not be called |

@byhand
Q: `{ Handle a{3, counting}; Handle b{4, counting}; }` Both use the same `counting`. What is `count` afterwards?
A: 2. Each wrapper destroys its own handle, once.
Q: Suppose the destructor calls the deleter without asking anything first. Which row of the table gives the wrong count?
A: The second: 1 where it should be 0. The first still shows 0, but only because a wrapper made with `Handle h;` has a deleter with no counter to add to. It was called all the same.
Q: Use the map in Step 3. Name the ways a wrapper can be empty when its destructor runs.
A: Made with no handle, released, moved from, or after `Reset()` with no argument.

**Also required.** Step 4's rules: `noexcept` again on both definitions, and no `explicit`.

**Write** the owning constructor and the destructor.

@details Need a reminder? The member initialiser list
Step 1's `LogFile(const char* path) : f_(std::fopen(path, "w")) {}` has one. The part after the colon gives each member
its value before the body runs, so the body can be empty.
@end

@details Need a reminder? What explicit is for
`explicit` on a constructor stops a bare handle from turning into a wrapper where nobody wrote one. Passing a handle to
a function that takes a wrapper could otherwise hand its ownership away without a word in the code.
@end

@nudge
The class has two members, declared at its bottom. After the constructor, what should each one hold?

@nudge
Your destructor also runs for an empty wrapper. What must it ask before it calls the deleter?

@nudge
How do you write "no handle" for a type you know nothing about? It is this step's new word.

@mine The constructor's body is empty because the initialiser list did all the work.

@seen

## Step 6 · Get and operator bool {quick sim=6} `[[nodiscard]] HandleT Get() const noexcept;   [[nodiscard]] explicit operator bool() const noexcept;`

Vulkan's calls want the raw handle, not your wrapper: Step 2's "fill this buffer" takes a `VkBuffer`. `Get` hands it
out, and the wrapper stays the owner. `operator bool` lets a caller write `if (h)`.

```
Handle h{7, counting};     // h: [7]
int raw = h.Get();         // raw is 7.   h: [7], still the owner
if (h) { }                 // true: h holds a handle

Handle e;                  // e: [empty]
int none = e.Get();        // none is 0, the empty value
if (e) { }                 // false: e holds nothing
```

**The contract.** `Get` returns the handle held, or the empty value, and changes nothing. `operator bool` is true
exactly when a handle is held.

No test asks a wrapper that holds a handle for its `bool`, so the `true` on the third line is checked only by reading
your code.

@byhand
Q: After `int raw = h.Get();`, who must destroy the handle: the caller, or `h`? What if the caller destroys it too?
A: `h` must. `Get` gives a look, not ownership. If the caller destroys it as well, it is destroyed twice.

**Also required.** `const noexcept` on both (Step 4), and no return type in front of `operator bool`.

**Write** `Get` and `operator bool`.

@details Need a reminder? A conversion operator outside its class
A conversion operator's name already says what it returns, which is why it is written with no return type. With `explicit` on its declaration, `if (h)` still compiles, while
`h + 1` and `a == b` do not ("Why operator bool is explicit", under Going deeper).
@end

@nudge
Each body is a single `return`. What does each one return?

@nudge
`operator bool` asks a question you have already written once, in Step 5. Which?

@mine

@seen

## Step 7 · Release {quick sim=7} `[[nodiscard]] HandleT Release() noexcept;`

Sometimes other code will destroy the handle itself: a C library, another container. Then your wrapper must let go
without destroying. `Release` is the way out of Owning that destroys nothing.

```
{
    Handle h{13, counting};     // h: [13]                        count 0
    int raw = h.Release();      // raw is 13.   h: [empty]        count 0
}                               // h is empty: nothing happens    count 0
```

Handle 13 is still alive. Whoever holds `raw` must destroy it now.

**The contract.** Returns the handle that was held. Leaves the wrapper empty. Calls no deleter.

@byhand
Q: A version empties the member first, and then returns the member. What does the caller get?
A: 0. Handle 13 is lost and nobody can destroy it any more: a leak. So something must happen before the member is emptied.
Q: `h.Release();` on a line of its own. Who destroys handle 13 now?
A: Nobody. The wrapper gave it up and nothing took it. The declaration's `[[nodiscard]]` makes the compiler warn about exactly this line. MSVC 19.51 says `warning C4858: discarding return value: ownership is transferred; dropping this leaks the handle`.
Q: `h` is already empty. What does `h.Release()` return?
A: The empty value. No test checks this one; it follows from the contract.

**Write** `Release`.

@nudge
The caller needs the old value, and the member must end up empty. Which of those two has to happen first?

@nudge
Where can the old value wait while you empty the member?

@mine

@seen

## Step 8 · What && and std::move really do {background}

**What it is for.** `Handle target{std::move(source)};` hands a handle from one wrapper to another. `return` can hand a
wrapper out of a function this way, and a growing `std::vector` does it to every element it holds.

Three pieces, one at a time.

A {{move|move|moves,moved,moving|Handing what an object owns to another object. What the first one is left with is up to its class: a UniqueHandle is left empty.}} is
handing what an object owns to another object.

A parameter written `UniqueHandle&& other` is an {{rvalue reference|rvalue-reference|rvalue references,&&|A reference to an object that is being given away: a temporary, or one the caller marked with std::move. A function taking one may empty it.}}:
a reference to an object that is being given away. A function that takes one is allowed to empty it.

`std::move(x)` moves nothing. It is only a label that says "you may empty `x`". The moving is done by the function the
label selects, and that function is code you write. So "moved-from" has no meaning of its own: it is whatever your code
leaves behind. For this class that must be Empty, or two wrappers own one handle.

**One handle, by numbers.**

```
{
    Handle source{7, counting};           // source: [7]                       count 0
    Handle target{std::move(source)};     // target: [7]    source: [empty]    count 0
}                                         // target destroys 7; source has
                                          // nothing to destroy                count 1
```

And the wrong version, where the move leaves the source as it was:

```
{
    Handle source{7, counting};           // source: [7]                       count 0
    Handle target{std::move(source)};     // target: [7]    source: [7]        count 0
}                                         // target destroys 7, then source
                                          // destroys 7 again                  count 2
```

@figure move

@details Need a reminder? References
`UniqueHandle& other` is another name for the caller's own object, not a copy of it. Change `other` and the caller's
object changes. `UniqueHandle&& other` is the same, for an object the caller is giving away.
@end

## Step 9 · The move constructor {think sim=9} `UniqueHandle(UniqueHandle&& other) noexcept;`

It builds a new wrapper that takes over from `other`. The new wrapper has only just been made, so there is nothing to
destroy first.

The deleter travels with its handle, because it is how that handle gets destroyed.

Step 8's first trace is this function's first example.

**The contract.** The new wrapper holds `other`'s handle and deleter. `other` is left empty.

One more case, where you never write `std::move` yourself:

```
{
    std::vector<Handle> handles;
    handles.reserve(1);                     // room for one element
    handles.emplace_back(1, counting);      // handles: [1]            count 0
    handles.emplace_back(2, counting);      // handles: [1] [2]        count 0
    handles.emplace_back(3, counting);      // handles: [1] [2] [3]    count 0
}                                           // all three destroyed     count 3
```

The vector had room for one. To take handle 2 it gets a bigger block, puts each element into it with your move
constructor, and destroys the old elements. The old ones must be empty by then, or `count` would not stay at 0.

@byhand
Q: The vector trace, with a move constructor that forgets to empty the source. What is `count` straight after handle 2 is added, while the vector still lives?
A: 1, where it should be 0. The old element still held handle 1 when it was destroyed, so handle 1 died while the vector's new element was still using it.
Q: A move constructor that takes the handle and leaves the deleter behind. In Step 8's first trace, what is `count` at the end?
A: 0, where it should be 1. `target` calls a deleter of its own that counts nothing. The deleter that knew how to destroy handle 7 was never called.
Q: `source` is empty. After `Handle target{std::move(source)};`, what does `target` hold? Is anything destroyed?
A: Nothing, and nothing. No test checks this one; it follows from the contract.

**Also required.** `noexcept`, written again on the definition. It is a promise that this move cannot fail, and here it
is true: copying a number cannot fail, and neither can moving a deleter that holds only pointers, as the tests' does. `std::vector` reads the promise before it puts its elements into a bigger block.
Take the deleter with `std::move` (Step 8); for the tests' small deleter a plain copy passes every test too, so that
one is checked only by reading your code.

**Write** the move constructor.

@details Need a reminder? reserve and emplace_back
`handles.reserve(1)` makes room for one element without adding any. `handles.emplace_back(1, counting)` builds a new
element at the end, in place, from the arguments given: here as `Handle{1, counting}`. The new element itself is built in place, not moved; when
there is no room, the vector still moves the old ones (the trace above).
@end

@details Deeper: what the vector does with the promise
`std::vector` promises, whenever it can, that a failed `push_back` leaves it exactly as it was. So before it puts its
elements into a bigger block it asks whether doing so could throw halfway. A type whose move constructor is `noexcept`
is moved, and a failure leaves the vector as it was. A type that cannot be copied and has no `noexcept` is still moved,
but the promise is gone: a move that threw would leave the vector half-moved. A type that can be copied, with a move
that might throw, is copied instead, element by element, at every growth.

`UniqueHandle` is the first kind. With `noexcept` taken off the declaration as well, the tests do not build:
`TestCraft.cpp`, compiled with every lesson's tests, stops. MSVC 19.51 says `error C2338: static assertion failed:
'Move must be noexcept: vector uses move_if_noexcept and copying is deleted'`.
@end

@nudge
There are two members to take from `other`, and one member of `other` to change. Which is which?

@nudge
After you have taken the handle, what does `other` still hold? What will its destructor do with it?

@mine

@seen

## Step 10 · Move assignment {think sim=10} `UniqueHandle& operator=(UniqueHandle&& other) noexcept;`

Move assignment hands a handle to a wrapper that already exists. So this is the move constructor's job with two new
questions. The target may already own a handle. And the source may be the target itself.

This example needs two deleters, to show which one destroys what:

```
int countA = 0, countB = 0;
CountingDeleter A{&countA};         // each call of A adds 1 to countA
CountingDeleter B{&countB};         // each call of B adds 1 to countB
{
    Handle target{1, A};            // target: [handle 1, deleter A]     countA 0   countB 0
    Handle source{2, B};            // source: [handle 2, deleter B]

    target = std::move(source);     // handle 1 is destroyed now, by A   countA 1   countB 0
                                    // target: [handle 2, deleter B]
                                    // source: [empty]
}                                   // target destroys handle 2, with B  countA 1   countB 1
```

**The contract.** Destroys what the target held, takes `other`'s handle and deleter, and leaves `other` empty. If the
two are the same object, changes nothing. Returns the target, as assignment operators do.

One more case, the same object under two names:

```
{
    Handle h{9, counting};      // h: [9]                              count 0
    Handle& alias = h;          // alias is another name for h, not a second wrapper
    h = std::move(alias);       // nothing changes.   h: [9]           count 0
}                               // h destroys 9                        count 1
```

Nobody writes that on purpose. But `items[i] = std::move(items[j])`, when `i` happens to equal `j`, is the same thing.

@byhand
Q: A version takes the source's handle first, and then destroys "what the target holds". In the first trace, which handle dies?
A: 2, the one just taken. The target now owns a dead handle, and handle 1 leaks.
Q: A version with no same-object check, in the second trace. Walk it: destroy what the target holds, take `other`'s handle, empty `other`. What does the wrapper hold at the end?
A: Nothing. Handle 9 was destroyed although nobody asked for that, and since `other` is the target, emptying `other` emptied the target.
Q: `target` is empty and `source` holds 4. What is destroyed during the assignment?
A: Nothing: there was nothing to destroy. `target` then holds 4. No test checks this one; it follows from the contract.

**Also required.** The return type is written in full, `UniqueHandle<HandleT, DeleterT>&`: in front of the two colons
the bare class name is not accepted.

**Write** move assignment.

@details Deeper: writing it with Swap and a temporary
The header's `Swap` (Step 12) can write this operator, but only through a temporary: move `other` into a local wrapper,
then swap this wrapper with that local one. That is correct, because the old handle ends up in the local wrapper and is
destroyed when it ends, before the operator returns. Swapping with `other` itself leaves the old handle in `other`
until `other` is destroyed, which is too late: the tests check that it is destroyed during the assignment.
@end

@nudge
Three things have to happen: take, destroy the old one, check for the same object. In what order?

@nudge
`this` is a pointer and `other` is a reference. How do you ask "are these the same object"?

@nudge
"Destroy what I hold, if anything" is something you have already written. Where?

@mine

@seen

## Step 11 · Reset {think sim=11} `void Reset(HandleT handle = HandleT{}) noexcept;`

`Reset` trades what is held for a new raw handle, or for nothing. Example: a buffer has become too small, so a bigger
one is made in its place. Same wrapper, new handle. The wrapper keeps its deleter: the new handle is the same kind of
thing, and is destroyed the same way.

```
{
    Handle h{5, counting};     // h: [5]                                   count 0
    h.Reset(6);                // handle 5 is destroyed now.  h: [6]       count 1
    h.Reset();                 // handle 6 is destroyed now.  h: [empty]   count 2
}                              // h is empty: nothing happens              count 2
```

**The contract.** Destroys the handle held, if there is one, then holds the handle given. If the handle given is the
one already held, changes nothing.

One more case, the handle it already holds. This is what `h.Reset(h.Get())` does:

```
{
    Handle h{5, counting};     // h: [5]                      count 0
    h.Reset(5);                // nothing changes.  h: [5]    count 0
}                              // h destroys 5                count 1
```

@byhand
Q: The second trace, with no same-handle check: destroy 5, then hold 5. What does the wrapper own? What is `count` when its scope ends?
A: A handle that is already dead. `count` ends at 2: destroyed twice.
Q: An empty wrapper, then `Reset(8)`. What is destroyed? What does it hold?
A: Nothing is destroyed, and it holds 8. No test checks this one; it follows from the contract.
Q: `Release()` and `Reset()` both leave the wrapper empty. What is the difference for the handle?
A: After `Release()` it is alive, and the caller owns it. After `Reset()` it is destroyed.

**Also required.** No `= HandleT{}` on the definition (Step 4).

**Write** `Reset`.

@nudge
This has move assignment's shape, with a raw handle in place of a wrapper. What were its questions, and in what order?

@nudge
With `Reset()` the new handle is the empty value. Does your last line still run?

@mine

@seen

## Step 12 · Swap {quick sim=12} `void Swap(UniqueHandle& other) noexcept;`

Two wrappers trade what they hold. `A` and `B` are Step 10's two counting deleters.

```
{
    Handle a{1, A};     // a: [handle 1, deleter A]
    Handle b{2, B};     // b: [handle 2, deleter B]

    a.Swap(b);          // a: [handle 2, deleter B]
                        // b: [handle 1, deleter A]
                        // nothing destroyed                      countA 0   countB 0
}                       // handle 1 destroyed by A, 2 by B        countA 1   countB 1
```

**The contract.** Each wrapper ends with the other's handle and deleter. Nothing is destroyed.

@byhand
Q: A version swaps the handles and leaves the deleters where they were. Which deleter destroys handle 1?
A: B. For real buffers from two different devices, each deleter remembers its own device, so handle 1 would be destroyed on the wrong one.

**Write** `Swap`.

@details Need a reminder? std::swap
`std::swap(x, y)` exchanges two values. It comes from `<utility>`, which the header already includes.
@end

@nudge
How many members does each wrapper have? How many exchanges is that?

@nudge
The parameter is `UniqueHandle&`, not `&&`. What does that tell you about `other` afterwards?

@mine

@seen

# Run the tests

## Step 13 · Run the tests {quick}

From the `frg` folder, the first line runs this lesson's tests, and the second prints the test library's full output,
with the file and line of each failing check.

```
cd frg
TestEngine.bat 1
TestEngine.bat 1 verbose
```

A failing test prints why it matters and a hint. The table says which step makes each test pass, as measured by
running the steps in order:

@tests
A default-constructed wrapper owns nothing | `Get()` gives the empty value, and its `bool` is false
An owned handle is destroyed exactly once | count 0 while the wrapper lives, 1 after
An empty wrapper destroys nothing | both rows of Step 5's table: count 0
Moving transfers ownership and leaves the source empty | nothing destroyed by the move, one destroy at the end
Move assignment destroys what the target already held | the old handle, not the one taken
Self move assignment does not destroy the handle | the same-object check
Release hands ownership to the caller without destroying | the caller gets the handle, and count stays 0
Reset destroys the old handle and adopts the new one | `Reset()` with no argument leaves it empty
Resetting to the same handle does not destroy it twice | the same-handle check
Swap exchanges ownership without destroying anything | the deleters travel too
A vector of handles keeps every handle alive when it grows | the moved-from elements own nothing
The type advertises the ownership guarantees it relies on | no copies, `noexcept` moves; it reads only the given declarations

**Done when** all 12 pass. Then say to yourself, in your own words, what `noexcept` on the move constructor changes,
and why `operator bool` is `explicit`.

@details Deeper: how the tests themselves were tested
36 wrong versions of my answer, each with one mistake, were run. 24 of them (a missing check, a step in the wrong
order, a member left out of `Swap`) fail at least one of these tests. {os|10|6} never reach the tests, because the build
refuses them. {os|9 break the compiler's own rules (a `noexcept` or a `const`|5 break the compiler's own rules (a `const`} left out, `explicit` or a default argument
written again, a return type written where there is none or cut short). The {os|tenth|sixth}, the move constructor's `noexcept`
taken off its declaration too, stops at a `static_assert` in `TestCraft.cpp`. {os|2|6} pass all 12{os||. Four of them leave
`noexcept` out of one definition, which GCC builds with a warning (clang and MSVC refuse them). The other two are the ones}{os|, and| that} the steps {os|say so where
they belong|tell you about}: an `operator bool` that is always `false` (Step 6), and a deleter copied instead of moved (Step 9). One
more, Step 10's temporary and `Swap`, is correct and passes all 12.
@end

@box At work
In a test app with Setup, ExecuteIteration and Cleanup, every early return from a failed Setup can skip part of
Cleanup. With each object held in a wrapper there is nothing to skip: it is destroyed when its owner is, on every path.
C++ destroys members in the reverse order of their declaration, so declare the device first and it goes last, after
the buffers made from it.
@end

# Going deeper

None of this is needed to pass the tests: it is the design behind the class.

@details Why one template, not a class per kind
Vulkan has dozens of kinds of object you destroy: buffers, images, image views, samplers, shader modules, pipelines,
pipeline layouts, descriptor pools, command pools, fences, semaphores and more, each met later in the course. Each has
its own `vkDestroyX` function.

One way to wrap them is one class each: `OwnedBuffer`, `OwnedImage`, `OwnedSampler`. It is easy to write and reads well
at the call site. It also means dozens of copies of the same move constructor, the same move assignment and the same
check in the same destructor. That is as many chances to make a mistake that only one copy contains. Here is that
mistake, in a move assignment that is easy to write and easy to miss:

```
OwnedImage& operator=(OwnedImage&& other) {
    image_ = other.image_;              // what about the image we already held?
    other.image_ = VK_NULL_HANDLE;
    return *this;
}
```

It leaks the image the target already held, but only when you assign over a wrapper that already owned something. If
that code exists in one place you fix it in one place; if it exists in dozens, all but one are right and you are
hunting the one that is not.

A template is that code written once. Its costs are real: template error messages are long, the code must live in a
header, and the type name gets longer at every use. FRG keeps the long name out of sight: most kinds of object have a
small class of their own (`Buffer`, `Image`, ...) that holds a `UniqueHandle` member, so call sites read `Buffer`
rather than `UniqueHandle<VkBuffer, BufferDeleter>`. Two write their own destructor and moves instead: the memory
allocator, which owns many blocks of memory at once (Lesson 11, Step 13), and the acceleration structure (Lesson 118,
Step 10).
@end

@details Why the deleter is a template parameter, stored by value
The template cannot know whether it holds a buffer or a fence, so something has to supply the destroy call. There are
three ways to hold that something:

- **A function pointer, stored as a member.** Every wrapper carries eight more bytes (on a 64-bit build). Every
  destroy is an indirect call the compiler usually cannot inline. And the pointer cannot carry context:
  `vkDestroyBuffer` needs the `VkDevice`, and a function taking only the handle has nowhere to keep it. For most Vulkan objects it does not work at all.
- **A `std::function`.** A lambda can capture the device, so context works. It costs 64 bytes per wrapper, may
  allocate on the heap, and calls through an indirection: the wrong trade for a class meant to be as cheap as the
  handle. (64 bytes is what MSVC 19.51's standard library measures; other libraries differ.)
- **A type, given as a template parameter and stored by value.** What this class does. The deleter is a small struct:

```
struct InstanceDeleter {                 // needs no context
    void operator()(VkInstance i) const noexcept { vkDestroyInstance(i, nullptr); }
};

struct BufferDeleter {                   // needs the device, so it holds one
    VkDevice owner;
    void operator()(VkBuffer b) const noexcept { vkDestroyBuffer(owner, b, nullptr); }
};
```

Each wrapper carries exactly the context its handle needs and nothing else, and the destroy call is a direct call the
compiler can see. This is why `std::unique_ptr` takes its deleter as a second template parameter: with a stateless
deleter it can be as small as a plain pointer. The standard does not require that, but MSVC 19.51's library, measured
here, gives 8 bytes for both `std::unique_ptr<int>` and `int*`.
@end

@details What the class deliberately does not do
**It does not create handles.** Creating a buffer needs a size and several settings of its own (Lesson 15); creating
a pipeline needs far more (Lesson 21). If the owner also created, there would be one wrapper per way of creating: a
class per kind again, through the back door. Ownership is the same for all of them, so it lives on its own.

**It does not know about Vulkan.** The template never names a Vulkan type. That is what lets this lesson's tests use a
plain `int` as the handle and a deleter that counts its calls: no GPU, no driver, no window, so the tests run anywhere.

**It does not report errors.** A destructor that throws while an exception is already unwinding the stack ends the
program. Vulkan's own `vkDestroy` functions return `void` as well (all 52 `vkDestroy` commands in the Vulkan 1.4.357 registry, extensions included and aliases not counted), so they have no way to
report a failure either.
Errors belong to the code that creates things, which is Lesson 10.
@end

@details Why operator bool is explicit, in detail
```
if (handleA == handleB) { }   // with a plain operator bool: compares two bools, not two handles
int n = handle + 1;           // compiles, and means nothing
```

A conversion operator without `explicit` can fire anywhere its target type would be accepted. So `handle` becomes a
`bool`, and a `bool` then becomes an `int` under the ordinary arithmetic rules: for a wrapper that holds a handle,
`handle + 1` quietly becomes `true + 1`, which is 2. Nothing warns, because every step is legal.

Marking it `explicit` removes it from ordinary conversions. But it stays in the places that ask for a truth value by
their nature:

- the conditions of `if`, `while` and `for`
- the operands of `&&`, `||` and `!`
- the condition of `?:`.

So `if (handle)` still reads naturally while `handle + 1` stops compiling. `std::unique_ptr` and `std::optional` do exactly this, for exactly this reason.
@end

@details Why the default constructor is = default rather than {}
Declare any constructor and the compiler stops writing the default one for you, on the reasoning that you have now said
how the type is built. `= default` asks for the generated one back.

`{}` would also give you a default constructor, and at the call site you cannot tell them apart. The compiler can: a
`= default` constructor can be trivial, which lets the language create an array `T a[N]` of the type without running
any code, and a `{}` one never is. For this class the difference does not show, because `handle_` has a member initialiser
(`{}`), and that alone makes default construction do work either way. So here `= default` buys you the constructor back
and states the intent; on a type whose members have no initialisers it would also keep it trivial.
@end

@details The rule of five, and why three of the five are enough here
Declaring a destructor stops the compiler generating the move operations. Declaring a move operation deletes the
generated copy operations. So once you write a destructor, which an owning type must, you have silently lost moves,
and once you write a move you have silently lost copies.

Losing the moves does not make a destructor-only class safe. Its copy operations are still generated (the rule is
deprecated, but still in the language), so `std::move` on it quietly selects the copy, and both objects destroy:
Step 1's bug again. Measured: a class with only a destructor, moved once, ran its "close" twice, and MSVC 19.51 warned
only with warning C5267 turned on (`/w15267`), not at `/W3` or `/W4`.

For this class that cascade gives exactly what is wanted: a destructor, a move constructor, a move assignment, and
copies deleted. The header still writes `= delete` on the copies, because it tells a reader the intent instead of
relying on them knowing the cascade.
@end

@details Why not just use std::unique_ptr
`std::unique_ptr` owns a pointer, and its empty state is the null pointer. In a 32-bit build (a program compiled for a
32-bit processor, whose pointers are 4 bytes), most Vulkan handles, buffers and images among them, are 64-bit
integers, not pointers, so they do not fit. (Checked here through the switch `vulkan_core.h` sets for such a build; no
32-bit build was run.) You can force it with
casts and a custom deleter, and some codebases do. The result is a type whose null checks compare something other than
what they say. Its error messages talk about pointers that do not exist. Writing the class yourself is cheaper
than explaining that for years.
@end

# Where this shows up next

- [Lesson 10](lesson:10) builds `Instance`, the first real Vulkan object, on this class: its Step 24 writes the
  deleters `UniqueHandle` calls, and Step 25 creates the instance. Nearly every resource after it follows the same
  pattern.
- Lesson 10 also returns objects like these from functions that can fail, which is why its `Result` needs a
  `Value() &&` that moves the object out.
- Lesson 03's warm-up gives you a colleague's class to fix, and a test to write that catches a bug their own tests
  miss.
