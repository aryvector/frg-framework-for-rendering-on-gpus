// fixit 124a - "The second arrow's head is a shaft." Run it, read what it reports, and fix Offsets.hpp; leave main.cpp
// as it is. main.cpp asks the colleague's Offsets for three arrows of two geometries, traced with two ray types, then
// works out every record a hit reads, offset + geometry x 2 + ray type, and passes when no two of them are the same.
#include "Offsets.hpp"

#include <cstdio>
#include <map>
#include <string>

int main()
{
    const uint32_t rayTypes = 2u;
    const std::vector<uint32_t> offsets = colleague::Offsets({2u, 2u, 2u}, rayTypes);
    const char* geometry[2] = {"head", "shaft"};
    std::map<uint32_t, std::string> owner;                         // each record, and the first hit that reads it
    int shared = 0;
    for (uint32_t i = 0; i < 3u; ++i)
    {
        std::printf("arrow %u at offset %u:", i, offsets[i]);
        for (uint32_t g = 0; g < 2u; ++g)
            for (uint32_t r = 0; r < rayTypes; ++r)
            {
                const uint32_t record = offsets[i] + g * rayTypes + r;
                const std::string who = "arrow " + std::to_string(i) + "'s " + geometry[g] + ", ray type " + std::to_string(r);
                std::printf(" %u", record);
                const auto [at, fresh] = owner.emplace(record, who);
                if (!fresh) ++shared;
            }
        std::printf("\n");
    }
    for (uint32_t i = 1; i < 3u; ++i)
        for (uint32_t g = 0; g < 2u; ++g)
        {
            const uint32_t record = offsets[i] + g * rayTypes;
            if (owner[record].rfind("arrow " + std::to_string(i), 0) != 0)
                std::printf("arrow %u's %s, ray type 0, reads record %u: %s's\n", i, geometry[g], record, owner[record].c_str());
        }
    if (shared == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d hits read a record another hit reads\n", shared);
    return 1;
}
