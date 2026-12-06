// EntryPoint.hpp - a colleague's reader for OpEntryPoint, the instruction that names a shader's entry point and lists
// the ids of its interface variables. "Tested on every shader we have."
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

struct EntryPoint
{
    uint32_t              executionModel{0};
    std::string           name;
    std::vector<uint32_t> interface;     // the ids after the name
};

// A literal string: four bytes to a word, the lowest first, ended by a 0 byte. `at` moves past it.
inline std::string ReadString(std::span<const uint32_t> words, size_t& at)
{
    std::string text;
    for (; at < words.size(); ++at)
        for (int byte = 0; byte < 4; ++byte)
        {
            const char c = static_cast<char>((words[at] >> (8 * byte)) & 0xFFu);
            if (c == '\0')
            {
                ++at;                    // the word holding the 0 is the name's last, whichever byte the 0 is in
                return text;
            }
            text += c;
        }
    return text;
}

// `words` is one OpEntryPoint instruction: its first word, the execution model, the function's id, the name, then ids.
inline EntryPoint ReadEntryPoint(std::span<const uint32_t> words)
{
    EntryPoint e;
    e.executionModel = words[1];
    size_t at = 3;
    e.name = ReadString(words, at);
    for (; at < words.size(); ++at)
        e.interface.push_back(words[at]);
    return e;
}
