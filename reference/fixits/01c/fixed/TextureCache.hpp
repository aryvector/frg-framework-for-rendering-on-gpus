// TextureCache.hpp - a colleague's code, from the material system. Not yours: read it as you would read theirs.
// Textures are loaded once and shared: Load returns the cached texture when the same one was loaded before.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// A GPU texture's id. 0 means "no texture".
class GpuTexture
{
public:
    GpuTexture() = default;
    explicit GpuTexture(std::uint32_t id) : id_{id} {}

    std::uint32_t Id() const { return id_; }
    explicit operator bool() const { return id_ != 0; }   // if (texture) still works; texture == other does not compile

private:
    std::uint32_t id_ = 0;
};

// Stands in for the file system and the upload: every file name maps to one texture id.
inline GpuTexture LoadFromDisk(const std::string& file)
{
    std::uint32_t id = 0;
    for (char c : file) id = id * 31u + std::uint8_t(c);
    return GpuTexture{id | 1u};                      // never 0
}

class TextureCache
{
public:
    GpuTexture Load(const std::string& file)
    {
        const GpuTexture fresh = LoadFromDisk(file);
        for (const GpuTexture& cached : textures_)
            if (cached.Id() == fresh.Id())           // loaded before: share it
                return cached;
        textures_.push_back(fresh);
        return fresh;
    }

    std::size_t Size() const { return textures_.size(); }

private:
    std::vector<GpuTexture> textures_;
};
