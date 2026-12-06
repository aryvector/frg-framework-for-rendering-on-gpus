/**
 * @file    main.cpp
 * @brief   Your application. Edit freely; nothing here is graded.
 * @details Built and run by run.bat. It exists so the library you are
 *          writing has a user, because a library with no user is a library
 *          whose mistakes you never find.
 *
 * @par What to build, and when
 * Each milestone uses only what you have implemented by that point. Do not
 * skip ahead: an application that needs a class you have not written yet is
 * how a study project stalls.
 *
 * <b>After Lesson 01</b> — anything. Wrap an int, a FILE*, a malloc'd pointer
 * in UniqueHandle and watch the deleter run. Five minutes, and it makes the
 * type concrete.
 *
 * <b>After Lesson 06</b> — print your GPUs. Enumerate them, run them through
 * ScoreDevice, and print the verdict for each including the reject reason.
 * Run it on every machine you can find. The first time it rejects something
 * for a reason you did not anticipate is the point of the exercise.
 *
 * <b>After Lesson 11</b> — hammer your allocator. Allocate and free thousands
 * of blocks in a random order and print the fragmentation as it goes. Try to
 * make LargestFree collapse while TotalFree stays high. If you cannot, your
 * merging is working.
 *
 * <b>After Lesson 17</b> — reflect a shader. Point it at a .spv file and print
 * the inputs, outputs, bindings and push constant size. Then point it at two
 * and check whether their stage interfaces agree.
 *
 * <b>End of Part 1 — `frginfo`</b>. Put those together into one tool: device
 * selection with reasons, limits, subgroup support, allocator statistics,
 * shader reflection. No window, because the engine cannot present yet. This is
 * close to the tool you reach for first when a bug report says "it does not
 * work on my machine", and every line of it is yours.
 *
 * <b>End of Part 2 — a model viewer</b>. The first one that renders. Load a
 * mesh, texture it, light it, orbit it, present it. This is the milestone worth
 * aiming at: it is where the thing you built stops being an exercise.
 *
 * <b>After Lesson 55</b> — dispatch something. A compute shader that fills an
 * image with a gradient, read back and written to a PNG. That is your own
 * engine doing what shadertool has been doing for you since Lesson 02, and the
 * first time the two halves of the course meet.
 *
 * <b>After Lesson 59</b> — upload on the transfer queue. Take the model
 * viewer's texture loading and move it to a dedicated queue, with the
 * semaphore and the ownership transfer. Then run it on the most capable GPU
 * you can reach, because that is the only machine where getting it wrong shows.
 *
 * <b>End of Part 3 — run your own shaders</b>. This is the one to aim at.
 *
 * Point your engine at the .frag files you wrote in Part 1 — the disc from
 * Lesson 07, the checkerboard from 08, the lit sphere from 09, the gradient
 * from 12 — and render them yourself. Hot reload on a keypress. A screenshot
 * key. The push constants shadertool gave you, supplied by your own code.
 *
 * You will have rebuilt shadertool. That is deliberate: it was scaffolding
 * that let you write shaders before the engine could run them, and by the end
 * of Part 3 you do not need it. Keep it for the specs, which still check your
 * work — but the rendering can be yours now.
 *
 * A useful test of whether it really works: take a shader you wrote in Part 1,
 * run it through your engine and through shadertool at the same resolution,
 * and diff the two PNGs. If they match pixel for pixel, your push constants,
 * your coordinate conventions and your colour handling all agree with a
 * reference implementation. If they do not, the difference tells you which.
 */
#include <Core/UniqueHandle.hpp>

#include <cstdio>

namespace
{

struct NoisyDeleter
{
    void operator()(int handle) const noexcept
    {
        std::printf("destroying handle %d\n", handle);
    }
};

} // namespace

int main()
{
    std::printf("FRG app starting\n");

    {
        FRG::Core::UniqueHandle<int, NoisyDeleter> handle{7, NoisyDeleter{}};
        std::printf("holding handle %d\n", handle.Get());

        // Move it and watch which object ends up owning the handle.
        FRG::Core::UniqueHandle<int, NoisyDeleter> moved{std::move(handle)};
        std::printf("after the move, source owns something: %s\n",
                    static_cast<bool>(handle) ? "yes" : "no");
    }   // the deleter runs here, exactly once

    std::printf("FRG app finished\n");
    return 0;
}
