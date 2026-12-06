/**
 * @file    Test01UniqueHandle.cpp
 * @brief   Lesson 01. Ownership semantics, verified mechanically.
 * @details A fake handle type with a destruction counter lets these tests
 *          assert things you would otherwise only hope were true: destroyed
 *          exactly once, never twice after a move, safe when moved from.
 *          No GPU, no driver, microseconds.
 */
#include "TestSupport.hpp"
#include <Core/UniqueHandle.hpp>

#include <type_traits>
#include <utility>
#include <vector>

namespace
{

/// Stands in for a Vulkan handle: a plain value, null when zero.
using FakeHandle = int;

/// Counts destructions, and remembers which handle it destroyed last, so the
/// tests can check both rather than trust them. A count alone cannot tell
/// "destroyed the old handle" from "destroyed the one just adopted".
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

} // namespace

TEST_SUITE("L01")
{

FRG_TEST("A default-constructed wrapper owns nothing",
         "Every resource type in the engine has a valid empty state, so that a "
         "failed creation leaves an object that is still safe to destroy.",
         "Check that the default constructor leaves the handle value-initialised "
         "rather than uninitialised.")
{
    Handle handle;
    CHECK(handle.Get() == FakeHandle{});
    CHECK_FALSE(static_cast<bool>(handle));
}

FRG_TEST("An owned handle is destroyed exactly once",
         "The single most repeated correctness problem in a Vulkan engine is "
         "pairing each create call with exactly one destroy call.",
         "The destructor should invoke the deleter only when a handle is "
         "actually held.")
{
    int destroyCount = 0;
    {
        Handle handle{42, CountingDeleter{&destroyCount}};
        CHECK(destroyCount == 0);
    }
    CHECK(destroyCount == 1);
}

FRG_TEST("An empty wrapper destroys nothing",
         "Moved-from and default-constructed objects reach their destructor "
         "like any other. They must not call into the driver.",
         "Guard the destructor on whether a handle is held. The second wrapper "
         "here holds the null handle with a deleter that counts, so a destructor "
         "that calls the deleter without checking is seen.")
{
    int destroyCount = 0;
    {
        Handle defaulted;                                        // no deleter context at all
        Handle holdsNull{FakeHandle{}, CountingDeleter{&destroyCount}};   // a live deleter, nothing to destroy
        (void)defaulted;
        (void)holdsNull;
    }
    CHECK(destroyCount == 0);
}

FRG_TEST("Moving transfers ownership and leaves the source empty",
         "If the source keeps its handle, both objects destroy it and the "
         "second destroy is a use-after-free inside the driver.",
         "Steal the handle, then null the source's copy of it. Forgetting the "
         "second half is the classic version of this bug.")
{
    int destroyCount = 0;
    {
        Handle source{7, CountingDeleter{&destroyCount}};
        Handle target{std::move(source)};

        CHECK(target.Get() == 7);
        CHECK_FALSE(static_cast<bool>(source));
        CHECK(destroyCount == 0);
    }
    CHECK(destroyCount == 1);
}

FRG_TEST("Move assignment destroys what the target already held",
         "Overwriting an owner without destroying its previous handle leaks it, "
         "and Vulkan objects are not garbage collected.",
         "Three steps, in an order you should be able to justify: guard against "
         "self-assignment, release what you hold, then steal. The handle "
         "destroyed must be the target's old one (1), not the one it takes (2).")
{
    int firstCount = 0;
    int secondCount = 0;
    FakeHandle firstDestroyed = 0;
    {
        Handle target{1, CountingDeleter{&firstCount, &firstDestroyed}};
        Handle source{2, CountingDeleter{&secondCount}};

        target = std::move(source);

        CHECK(firstCount == 1);
        CHECK(firstDestroyed == 1);
        CHECK(target.Get() == 2);
        CHECK(secondCount == 0);
    }
    CHECK(secondCount == 1);
}

FRG_TEST("Self move assignment does not destroy the handle",
         "x = std::move(x) looks absurd but arises through references and "
         "container element shuffling. Releasing before checking destroys the "
         "handle you were about to adopt.",
         "Compare addresses before doing anything else.")
{
    int destroyCount = 0;
    {
        Handle handle{9, CountingDeleter{&destroyCount}};
        Handle& alias = handle;
        handle = std::move(alias);

        CHECK(handle.Get() == 9);
        CHECK(destroyCount == 0);
    }
    CHECK(destroyCount == 1);
}

FRG_TEST("Release hands ownership to the caller without destroying",
         "Release exists for handing a handle to code that will destroy it "
         "itself. If it destroyed as well, that would be a double free.",
         "Return the handle and null the member. Nothing else. If Release is "
         "right, check that the destructor skips an empty wrapper: this one is "
         "empty when it is destroyed, and its deleter still counts.")
{
    int destroyCount = 0;
    {
        Handle handle{13, CountingDeleter{&destroyCount}};
        const FakeHandle raw = handle.Release();

        CHECK(raw == 13);
        CHECK_FALSE(static_cast<bool>(handle));
    }
    CHECK(destroyCount == 0);
}

FRG_TEST("Reset destroys the old handle and adopts the new one",
         "Reset is how a resource is recreated in place, for instance a "
         "swapchain after a window resize.",
         "Destroy first, adopt second, and adopt even an empty handle: Reset() "
         "with no argument destroys what is held and leaves the wrapper empty. "
         "Then look again at what happens when the new handle equals the old one.")
{
    int destroyCount = 0;
    FakeHandle lastDestroyed = 0;
    {
        Handle handle{5, CountingDeleter{&destroyCount, &lastDestroyed}};
        handle.Reset(6);

        CHECK(destroyCount == 1);
        CHECK(lastDestroyed == 5);
        CHECK(handle.Get() == 6);

        handle.Reset();                       // no argument: destroy 6, hold nothing

        CHECK(destroyCount == 2);
        CHECK(lastDestroyed == 6);
        CHECK_FALSE(static_cast<bool>(handle));
    }
    CHECK(destroyCount == 2);
}

FRG_TEST("Resetting to the same handle does not destroy it twice",
         "Adopting a handle you just destroyed leaves the object owning "
         "something already dead, which fails later and far from the cause.",
         "Detect the case before destroying.")
{
    int destroyCount = 0;
    {
        Handle handle{5, CountingDeleter{&destroyCount}};
        handle.Reset(5);
        CHECK(destroyCount == 0);
        CHECK(handle.Get() == 5);
    }
    CHECK(destroyCount == 1);
}

FRG_TEST("Swap exchanges ownership without destroying anything",
         "Swap must not be implemented in terms of destruction; it is the "
         "primitive that other operations are built from.",
         "Exchange both members. std::swap on each is fine. Each deleter must "
         "travel with its handle, so handle 1 is still destroyed by its own.")
{
    int firstCount = 0;
    int secondCount = 0;
    FakeHandle firstDestroyed = 0;
    FakeHandle secondDestroyed = 0;
    {
        Handle a{1, CountingDeleter{&firstCount, &firstDestroyed}};
        Handle b{2, CountingDeleter{&secondCount, &secondDestroyed}};

        a.Swap(b);

        CHECK(a.Get() == 2);
        CHECK(b.Get() == 1);
        CHECK(firstCount == 0);
        CHECK(secondCount == 0);
    }
    CHECK(firstCount == 1);
    CHECK(secondCount == 1);
    CHECK(firstDestroyed == 1);       // handle 1's own deleter destroyed it, wherever it went
    CHECK(secondDestroyed == 2);
}

FRG_TEST("A vector of handles keeps every handle alive when it grows",
         "When a std::vector runs out of room it moves each element into a bigger "
         "block and destroys the old ones. If a move leaves the source holding the "
         "handle, destroying the old element destroys the handle the new one holds.",
         "Check that the move constructor sets other.handle_ to HandleT{} after "
         "taking it.")
{
    int destroyCount = 0;
    {
        std::vector<Handle> handles;
        handles.reserve(1);
        handles.emplace_back(1, CountingDeleter{&destroyCount});
        handles.emplace_back(2, CountingDeleter{&destroyCount});
        handles.emplace_back(3, CountingDeleter{&destroyCount});

        CHECK(handles.size() == 3);
        CHECK(destroyCount == 0);
    }
    CHECK(destroyCount == 3);
}

FRG_TEST("The type advertises the ownership guarantees it relies on",
         "These properties are what the standard library inspects to decide "
         "whether your type can be stored, moved or sorted efficiently.",
         "All of these follow from the declarations in the header. If one fails "
         "you have added something that changed the type's character.")
{
    CHECK_FALSE(std::is_copy_constructible_v<Handle>);
    CHECK_FALSE(std::is_copy_assignable_v<Handle>);
    CHECK(std::is_nothrow_move_constructible_v<Handle>);
    CHECK(std::is_nothrow_move_assignable_v<Handle>);
    CHECK(std::is_nothrow_destructible_v<Handle>);

    FRG_ADVISE(std::is_nothrow_default_constructible_v<Handle>,
               "UniqueHandle is not nothrow-default-constructible. Empty "
               "construction cannot fail, so the default constructor should be "
               "noexcept; without it, containers take slower paths.");

    struct ExpectedLayout { FakeHandle handle; CountingDeleter deleter; };
    FRG_ADVISE(sizeof(Handle) <= sizeof(ExpectedLayout),
               "UniqueHandle is larger than a plain struct holding the same two "
               "members. That means an extra member or unintended padding.");
}

} // TEST_SUITE
