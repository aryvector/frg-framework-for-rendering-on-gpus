// Lesson 85, App B's table of materials: the calls App B makes to Lesson 41's BindlessIndexAllocator over its first
// three frames (12 slots, 1 frame in flight), and what each slot holds while each frame is being drawn, after the app
// has made the next season's materials ready. Run against the reference allocator by slots.py.
//   name      a material the frame being drawn reads, and the next frame will too
//   (name)    given back for the next season: the frame being drawn still reads it, so the slot waits
//   +name     the next season's, written while the frame is drawn into a slot no draw reads
//   .         free
#include <Descriptors/BindlessIndex.hpp>

#include <array>
#include <cstdio>
#include <string>

int main()
{
    FRG::Descriptors::BindlessIndexAllocator slots(12u, 1u);
    std::array<std::string, 12> row;
    row.fill(".");
    const auto add = [&](const std::string& name) {
        const auto slot = slots.Acquire();
        if (!slot) { std::printf("the table is full at %s\n", name.c_str()); return 99u; }
        row[*slot] = name;
        return *slot;
    };
    // Setup: the five materials that last the year, then spring's three.
    for (const char* name : {"bark", "pine", "rock", "snow", "culled"}) add(name);
    uint32_t birch = add("birch"), maple = add("maple"), ground = add("ground");
    const auto turn = [&](uint32_t& slot, const std::string& name) {
        if (!slots.Release(slot)) std::printf("slot %u was not in use\n", slot);
        row[slot] = "(" + name + ")";
        slot = add("+" + name);
    };
    const auto frame = [&](int f, bool groundChanges) {
        // ExecuteIteration: the last frame is over; this frame is recorded and submitted with the slots as they are;
        // then the next season's materials are made ready while it is drawn.
        slots.EndFrame();
        for (std::string& r : row)
        {
            if (r[0] == '(') r = ".";            // what waited is free: the frame that read it is over
            if (r[0] == '+') r = r.substr(1);    // what was made ready is this frame's
        }
        std::printf("drawn in frame %d: the birch from slot %u, the maple from slot %u, the ground from slot %u\n", f, birch,
                    maple, ground);
        turn(birch, "birch"); turn(maple, "maple");
        if (groundChanges) turn(ground, "ground");
        std::printf("frame %d", f);
        for (const std::string& r : row) std::printf(" %s", r.c_str());
        std::printf("\n    in use %u, waiting %u\n", slots.InUse(), slots.Pending());
    };
    frame(0, false);   // spring is drawn; summer is made ready: the ground stays
    frame(1, true);    // summer is drawn; autumn is made ready
    frame(2, true);    // autumn is drawn; winter is made ready
    return 0;
}
