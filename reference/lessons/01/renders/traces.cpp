// Lesson 01's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 01 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
#include <Core/UniqueHandle.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// The tests' own types (frg/tests/Test01UniqueHandle.cpp), copied as they are.
using FakeHandle = int;
struct CountingDeleter
{
    int*        destroyCount  = nullptr;
    FakeHandle* lastDestroyed = nullptr;

    void operator()(FakeHandle handle) const noexcept
    {
        if (destroyCount != nullptr) {
            ++(*destroyCount);
        }
        if (lastDestroyed != nullptr) {
            *lastDestroyed = handle;
        }
    }
};
using Handle = FRG::Core::UniqueHandle<FakeHandle, CountingDeleter>;
// Step 9: "moving a deleter that holds only pointers, as the tests' does", cannot fail.
static_assert(std::is_nothrow_move_constructible_v<CountingDeleter> && std::is_nothrow_move_assignable_v<CountingDeleter>);

// Step 5, By hand: a deleter whose calls can be seen even when it was made with no counter (as in `Handle h;`).
struct RecordingDeleter { static inline int calls = 0; void operator()(FakeHandle) const noexcept { ++calls; } };
// Step 1 and At work: records the order in which objects are destroyed.
struct Rec { std::vector<int>* order; int id; ~Rec() { order->push_back(id); } };
// Step 9's reminder: counts moves, to show that emplace_back builds in place.
struct Probe { int v; static inline int moves = 0; explicit Probe(int x) : v(x) {} Probe(Probe&& o) noexcept : v(o.v) { ++moves; } };

// Step 1: every fclose is recorded and none closes, so the double close the page describes can be counted safely.
static std::vector<std::FILE*> g_closed;
extern "C" int fclose(std::FILE* f) { g_closed.push_back(f); return 0; }

//== block logfile
class LogFile {
    std::FILE* f_;
public:
    explicit LogFile(const char* path) : f_(std::fopen(path, "w")) {}
    ~LogFile() { if (f_) std::fclose(f_); }      // closed for you, always
};
//== end

TRACE(step1_copy)
{
    g_closed.clear();                                       //~
    {
        LogFile a{"a.log"};
        LogFile b = a;      // the compiler copies f_: two objects, one file
        CHECK(std::memcmp(&a, &b, sizeof a) == 0);
        CHECK(g_closed.empty());
    }                       // b closes the file. Then a closes it again.
    CHECK(g_closed.size() == 2 && g_closed[0] == g_closed[1] && g_closed[0] != nullptr);
}

TRACE(byhand_step1)
{
    // "Leave the scope any way you like (the end of the block, a return, an exception that is caught) and the file is closed."
    g_closed.clear();
    { LogFile a{"a.log"}; }
    CHECK(g_closed.size() == 1);
    [] { LogFile a{"a.log"}; return; }();
    CHECK(g_closed.size() == 2);
    try { LogFile a{"a.log"}; throw std::runtime_error("x"); } catch (const std::exception&) { }
    CHECK(g_closed.size() == 3);
    // "b closes the file. Then a closes it again": b, made second, is destroyed first.
    std::vector<int> order;
    { Rec a{&order, 1}; Rec b{&order, 2}; }
    CHECK(order.size() == 2 && order[0] == 2 && order[1] == 1);
    // "when a std::vector<LogFile> runs out of room, it copies every element into a bigger block and destroys the old ones"
    g_closed.clear();
    {
        std::vector<LogFile> logs;
        logs.reserve(2);
        logs.emplace_back("a.log");
        logs.emplace_back("b.log");
        std::FILE* held[2];
        std::memcpy(&held[0], &logs[0], sizeof(std::FILE*));
        std::memcpy(&held[1], &logs[1], sizeof(std::FILE*));
        CHECK(held[0] != nullptr && held[1] != nullptr && held[0] != held[1] && g_closed.empty());
        logs.emplace_back("c.log");                     // no room: a bigger block
        CHECK(logs.capacity() > 2);
        CHECK(g_closed.size() == 2 && ((g_closed[0] == held[0] && g_closed[1] == held[1]) || (g_closed[0] == held[1] && g_closed[1] == held[0])));
        CHECK(std::memcmp(&logs[0], &held[0], sizeof(std::FILE*)) == 0 && std::memcmp(&logs[1], &held[1], sizeof(std::FILE*)) == 0);
    }                                                   // the copies close a.log and b.log a second time, and c.log
    CHECK(g_closed.size() == 5);
}

TRACE(step5)
{
    int count = 0;
    CountingDeleter counting{&count};   // each call of counting adds 1 to count
    CHECK(count == 0);
    {
        Handle h{42, counting};         // h: [handle 42, deleter counting]     count 0
        CHECK(h.Get() == 42 && count == 0);
    }                                   // h's scope ends: counting(42)         count 1
    CHECK(count == 1);
}

TRACE(byhand_step5)
{
    int count = 0; FakeHandle last = -1;
    {   // the trace, with a deleter that also records which handle it destroyed: counting(42)
        Handle h{42, CountingDeleter{&count, &last}};
    }
    CHECK(count == 1 && last == 42);
    // the table: two more cases
    count = 0;
    {
        Handle h;
        CHECK(count == 0);
        WRONG("destructor_no_check", count == 0);
    }
    CHECK(count == 0);
    WRONG("destructor_no_check", count == 0);   // still 0: the default deleter has no counter, though it was called
    { FRG::Core::UniqueHandle<FakeHandle, RecordingDeleter> r; }   // made with no handle, as `Handle h;`
    CHECK(RecordingDeleter::calls == 0);
    WRONG("destructor_no_check", RecordingDeleter::calls == 1);   // the deleter was called all the same
    {
        Handle h{0, CountingDeleter{&count}};
        CHECK(count == 0);
    }
    CHECK(count == 0);
    WRONG("destructor_no_check", count == 1);   // the second row is wrong: 1 where it should be 0
    // By hand: two wrappers with the same counting
    count = 0;
    CountingDeleter counting{&count};
    { Handle a{3, counting}; Handle b{4, counting}; }
    CHECK(count == 2);
}

TRACE(step6)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    Handle h{7, counting};     // h: [7]
    CHECK(h.Get() == 7);
    int raw = h.Get();         // raw is 7.   h: [7], still the owner
    CHECK(raw == 7 && h.Get() == 7 && count == 0);
    if (h) { }                 // true: h holds a handle
    CHECK(static_cast<bool>(h));

    Handle e;                  // e: [empty]
    CHECK(e.Get() == 0);
    int none = e.Get();        // none is 0, the empty value
    CHECK(none == 0);
    if (e) { }                 // false: e holds nothing
    CHECK(!static_cast<bool>(e));
}

TRACE(byhand_step6)
{
    // "If the caller destroys it as well, it is destroyed twice."
    int count = 0;
    CountingDeleter counting{&count};
    {
        Handle h{7, counting};
        int raw = h.Get();
        counting(raw);          // the caller destroys it
        CHECK(count == 1);
    }                           // and h destroys it again
    CHECK(count == 2);
}

TRACE(step7)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {
        Handle h{13, counting};     // h: [13]                        count 0
        CHECK(h.Get() == 13 && count == 0);
        int raw = h.Release();      // raw is 13.   h: [empty]        count 0
        CHECK(raw == 13 && !h && count == 0);
        WRONG("release_emptied_first", raw == 0 && !h && count == 0);
    }                               // h is empty: nothing happens    count 0
    CHECK(count == 0);
    WRONG("release_emptied_first", count == 0);    // handle 13 is lost: nobody destroys it
}

TRACE(byhand_step7)
{
    int count = 0;
    CountingDeleter counting{&count};
    {
        Handle h{13, counting};
        (void)h.Release();      // the page's `h.Release();` on its own line (the warning: variants.py COMPILES)
        CHECK(!h);
    }
    CHECK(count == 0);          // nobody destroys handle 13
    Handle e;
    CHECK(e.Release() == 0);    // an empty wrapper gives back the empty value
}

TRACE(step8_right)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {
        Handle source{7, counting};           // source: [7]                       count 0
        CHECK(source.Get() == 7 && count == 0);
        Handle target{std::move(source)};     // target: [7]    source: [empty]    count 0
        CHECK(target.Get() == 7 && !source && count == 0);
    }                                         // target destroys 7; source has
                                              // nothing to destroy                count 1
    CHECK(count == 1);
    WRONG("move_deleter_not_taken", count == 0);   // target's own deleter counts nothing
}

TRACE(step8_wrong)
{
    // The page shows this trace for a move constructor that leaves the source holding its handle.  //~
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {
        Handle source{7, counting};           // source: [7]                       count 0
        WRONG("move_source_kept", source.Get() == 7 && count == 0);
        Handle target{std::move(source)};     // target: [7]    source: [7]        count 0
        WRONG("move_source_kept", target.Get() == 7 && source.Get() == 7 && count == 0);
    }                                         // target destroys 7, then source
                                              // destroys 7 again                  count 2
    WRONG("move_source_kept", count == 2);
}

// Step 8: "`return` can hand a wrapper out of a function this way". With two locals the compiler cannot build either in
// the caller's place, and a copy is refused (copying is deleted), so this compiles only because the return moves.
static Handle PickOne(bool first, int* count)
{
    Handle x{1, CountingDeleter{count}}, y{2, CountingDeleter{count}};
    if (first) return x;
    return y;
}

TRACE(byhand_step8)
{
    int count = 0;
    {
        Handle h = PickOne(true, &count);
        CHECK(h.Get() == 1 && count == 1);   // y destroyed at the function's end; x, moved from, destroyed nothing
    }
    CHECK(count == 2);
}

TRACE(step9)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {
        std::vector<Handle> handles;
        handles.reserve(1);                     // room for one element
        CHECK(handles.capacity() == 1 && handles.empty());
        handles.emplace_back(1, counting);      // handles: [1]            count 0
        CHECK(handles.size() == 1 && handles[0].Get() == 1 && count == 0);
        handles.emplace_back(2, counting);      // handles: [1] [2]        count 0
        CHECK(handles.size() == 2 && handles[0].Get() == 1 && handles[1].Get() == 2 && count == 0);
        WRONG("move_source_kept", count == 1);  // the old element still held handle 1 when it was destroyed
        handles.emplace_back(3, counting);      // handles: [1] [2] [3]    count 0
        CHECK(handles.size() == 3 && handles[0].Get() == 1 && handles[1].Get() == 2 && handles[2].Get() == 3 && count == 0);
    }                                           // all three destroyed     count 3
    CHECK(count == 3);
}

TRACE(byhand_step9)
{
    // By hand 1: the vector trace with a move constructor that keeps the source: handle 1 dies, while the new element holds it.
    {
        int count = 0; FakeHandle last = -1;
        std::vector<Handle> handles;
        handles.reserve(1);
        handles.emplace_back(1, CountingDeleter{&count, &last});
        handles.emplace_back(2, CountingDeleter{&count, &last});
        CHECK(count == 0 && handles[0].Get() == 1 && handles[1].Get() == 2);
        WRONG("move_source_kept", count == 1 && last == 1 && handles[0].Get() == 1);
    }
    // The reminder: reserve(1) adds no element; emplace_back builds one in place from its arguments, moving nothing.
    {
        std::vector<Probe> p;
        p.reserve(1);
        CHECK(p.empty() && p.capacity() == 1);
        p.emplace_back(5);
        CHECK(p.size() == 1 && p[0].v == 5 && Probe::moves == 0);
        p.emplace_back(6);                      // no room: the old element is moved, the new one built in place
        CHECK(p.size() == 2 && p[0].v == 5 && p[1].v == 6 && Probe::moves == 1);
    }
    // An empty source: the target holds nothing, and nothing is destroyed.
    int count = 0;
    {
        Handle source{0, CountingDeleter{&count}};
        Handle target{std::move(source)};
        CHECK(!target && !source && count == 0);
    }
    CHECK(count == 0);
}

TRACE(step10)
{
    int countA = 0, countB = 0;
    CountingDeleter A{&countA};         // each call of A adds 1 to countA
    CountingDeleter B{&countB};         // each call of B adds 1 to countB
    {
        Handle target{1, A};            // target: [handle 1, deleter A]     countA 0   countB 0
        CHECK(target.Get() == 1 && countA == 0 && countB == 0);
        Handle source{2, B};            // source: [handle 2, deleter B]
        CHECK(source.Get() == 2);

        target = std::move(source);     // handle 1 is destroyed now, by A   countA 1   countB 0
                                        // target: [handle 2, deleter B]
                                        // source: [empty]
        CHECK(countA == 1 && countB == 0 && target.Get() == 2 && !source);
    }                                   // target destroys handle 2, with B  countA 1   countB 1
    CHECK(countA == 1 && countB == 1);
}

TRACE(byhand_step10)
{
    // The trace again, with deleters that record which handle each destroyed.
    int countA = 0, countB = 0; FakeHandle lastA = -1, lastB = -1;
    {
        Handle target{1, CountingDeleter{&countA, &lastA}};
        Handle source{2, CountingDeleter{&countB, &lastB}};
        target = std::move(source);
        CHECK(lastA == 1 && lastB == -1);           // handle 1, by A
        WRONG("assign_destroys_adopted", lastA == 2 && target.Get() == 2);   // 2 dies, the one just taken
    }
    CHECK(lastB == 2 && countA == 1 && countB == 1); // handle 2, with B
    WRONG("assign_destroys_adopted", countA == 1 && lastA == 2 && countB == 1 && lastB == 2);   // both calls were on 2: handle 1 leaks
    // "Returns the target"
    {
        Handle t{1, CountingDeleter{}}, s{2, CountingDeleter{}};
        Handle& r = (t = std::move(s));
        CHECK(&r == &t);
    }
    // An empty target and a source holding 4: nothing destroyed, the target then holds 4.
    int count = 0;
    {
        Handle target;
        Handle source{4, CountingDeleter{&count}};
        target = std::move(source);
        CHECK(count == 0 && target.Get() == 4 && !source);
    }
    CHECK(count == 1);
}

TRACE(step10_self)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {
        Handle h{9, counting};      // h: [9]                              count 0
        CHECK(h.Get() == 9 && count == 0);
        Handle& alias = h;          // alias is another name for h, not a second wrapper
        CHECK(&alias == &h);
        h = std::move(alias);       // nothing changes.   h: [9]           count 0
        CHECK(h.Get() == 9 && count == 0);
        WRONG("assign_no_self_check", !h && count == 1);   // 9 destroyed, and the wrapper holds nothing
    }                               // h destroys 9                        count 1
    CHECK(count == 1);
}

TRACE(step11)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {
        Handle h{5, counting};     // h: [5]                                   count 0
        CHECK(h.Get() == 5 && count == 0);
        h.Reset(6);                // handle 5 is destroyed now.  h: [6]       count 1
        CHECK(h.Get() == 6 && count == 1);
        h.Reset();                 // handle 6 is destroyed now.  h: [empty]   count 2
        CHECK(!h && count == 2);
    }                              // h is empty: nothing happens              count 2
    CHECK(count == 2);
}

TRACE(byhand_step11)
{
    // Which handles Reset destroyed: 5, then 6.
    int count = 0; FakeHandle last = -1;
    {
        Handle h{5, CountingDeleter{&count, &last}};
        h.Reset(6);
        CHECK(last == 5);
        h.Reset();
        CHECK(last == 6);
    }
    // An empty wrapper, then Reset(8): nothing destroyed, it holds 8.
    count = 0;
    {
        Handle h{0, CountingDeleter{&count}};
        h.Reset(8);
        CHECK(count == 0 && h.Get() == 8);
    }
    CHECK(count == 1);
}

TRACE(step11_same)
{
    int count = 0;                                          //~
    CountingDeleter counting{&count};                       //~
    {
        Handle h{5, counting};     // h: [5]                      count 0
        CHECK(h.Get() == 5 && count == 0);
        h.Reset(5);                // nothing changes.  h: [5]    count 0
        CHECK(h.Get() == 5 && count == 0);
        WRONG("reset_no_same_check", h.Get() == 5 && count == 1);   // it holds a handle already destroyed
    }                              // h destroys 5                count 1
    CHECK(count == 1);
    WRONG("reset_no_same_check", count == 2);                       // destroyed twice
}

TRACE(step12)
{
    int countA = 0, countB = 0;                             //~
    CountingDeleter A{&countA};                             //~
    CountingDeleter B{&countB};                             //~
    {
        Handle a{1, A};     // a: [handle 1, deleter A]
        Handle b{2, B};     // b: [handle 2, deleter B]
        CHECK(a.Get() == 1 && b.Get() == 2);

        a.Swap(b);          // a: [handle 2, deleter B]
                            // b: [handle 1, deleter A]
                            // nothing destroyed                      countA 0   countB 0
        CHECK(a.Get() == 2 && b.Get() == 1 && countA == 0 && countB == 0);
    }                       // handle 1 destroyed by A, 2 by B        countA 1   countB 1
    CHECK(countA == 1 && countB == 1);
}

TRACE(byhand_step12)
{
    int countA = 0, countB = 0; FakeHandle lastA = -1, lastB = -1;
    {
        Handle a{1, CountingDeleter{&countA, &lastA}};
        Handle b{2, CountingDeleter{&countB, &lastB}};
        a.Swap(b);
    }
    CHECK(lastA == 1 && lastB == 2);                         // 1 by A, 2 by B
    WRONG("swap_handles_only", lastB == 1);                   // handle 1 destroyed by B
}

TRACE(byhand_at_work)
{
    // "C++ destroys members in the reverse order of their declaration": the device, declared first, goes last.
    std::vector<int> order;
    struct App { Rec device; Rec buffer; };
    { App app{{&order, 1}, {&order, 2}}; }
    CHECK(order.size() == 2 && order[0] == 2 && order[1] == 1);
}

// Going deeper: the move assignment of a one-class-per-object wrapper, and what it loses.
struct OwnedImage
{
    VkImage image_ = VK_NULL_HANDLE;
//== block owned_image
OwnedImage& operator=(OwnedImage&& other) {
    image_ = other.image_;              // what about the image we already held?
    other.image_ = VK_NULL_HANDLE;
    return *this;
}
//== end
};

TRACE(byhand_owned_image)
{
    VkImage one = reinterpret_cast<VkImage>(std::uintptr_t{1}), two = reinterpret_cast<VkImage>(std::uintptr_t{2});
    OwnedImage a{one}, b{two};
    a = std::move(b);
    CHECK(a.image_ == two && b.image_ == VK_NULL_HANDLE);   // image one is held by nobody now: leaked
}

//== block deleters
struct InstanceDeleter {                 // needs no context
    void operator()(VkInstance i) const noexcept { vkDestroyInstance(i, nullptr); }
};

struct BufferDeleter {                   // needs the device, so it holds one
    VkDevice owner;
    void operator()(VkBuffer b) const noexcept { vkDestroyBuffer(owner, b, nullptr); }
};
//== end
static_assert(sizeof(InstanceDeleter) == 1 && sizeof(BufferDeleter) == sizeof(VkDevice));

// "with a plain operator bool": a wrapper whose conversion is not explicit.
struct PlainBool { int h; operator bool() const { return h != 0; } };

TRACE(deeper_bool)
{
    PlainBool handleA{1}, handleB{2}, handle{1};            //~
    if (handleA == handleB) { }   // with a plain operator bool: compares two bools, not two handles
    CHECK((handleA == handleB) && handleA.h != handleB.h);   // two different handles compare equal
    int n = handle + 1;           // compiles, and means nothing
    CHECK(n == 2);                                           // true + 1
}
