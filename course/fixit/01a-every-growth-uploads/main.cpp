// main.cpp - given. Loads six textures into a list, as the level loader does, and counts the uploads.
#include "Texture.hpp"

#include <cstdio>
#include <vector>

int main()
{
    const char* names[] = {"grass", "rock", "sand", "water", "bark", "leaves"};
    std::vector<Texture> textures;          // no reserve: the loader does not know the count in advance
    for (const char* name : names)
        textures.push_back(Texture{name, std::vector<std::uint8_t>(4 * 256 * 256, 128)});

    // The level-select screen tints its own copy of the first texture, so it makes one on purpose: one more upload.
    Texture preview = textures[0];
    const int expected = int(textures.size()) + 1;

    std::printf("textures loaded: %zu, and one copy for the preview\n", textures.size());
    std::printf("uploads:         %d (expected %d)\n", UploadCount(), expected);
    if (UploadCount() != expected)
    {
        std::printf("FAIL: each texture should upload once, and the preview's copy once; %d more happened\n",
                    UploadCount() - expected);
        return 1;
    }
    std::printf("PASS\n");
    return 0;
}
