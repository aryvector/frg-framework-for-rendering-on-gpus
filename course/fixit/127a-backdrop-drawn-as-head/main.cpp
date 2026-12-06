// fixit 127a - "The backdrop is drawn as a head." Run it, read what it reports, and fix Branch.hpp; leave main.cpp as it
// is. main.cpp asks the colleague's Which about every hit the scene can commit: each arrow's head and shaft, and the
// backdrop's one geometry, and passes when each is the part it is.
#include "Branch.hpp"

#include <cstdio>

int main()
{
    using colleague::Part;
    struct Hit { uint32_t custom, geometry; Part is; const char* name; };
    const Hit hits[5] = {{0u, 0u, Part::Head, "arrow 0's head"}, {0u, 1u, Part::Shaft, "arrow 0's shaft"}, {1u, 0u, Part::Head, "arrow 1's head"},
                         {1u, 1u, Part::Shaft, "arrow 1's shaft"}, {2u, 0u, Part::Backdrop, "the backdrop"}};
    const char* names[3] = {"head", "shaft", "backdrop"};
    int wrong = 0;
    for (const Hit& h : hits)
    {
        const Part got = colleague::Which(h.custom, h.geometry);
        std::printf("custom index %u, geometry %u, %s: drawn as %s\n", h.custom, h.geometry, h.name, names[int(got)]);
        wrong += got != h.is;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 5 hits drawn as another part\n", wrong);
    return 1;
}
