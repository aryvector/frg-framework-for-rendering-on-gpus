// Texture.hpp - a colleague's texture class, from the asset loader. Not yours: read it as you would read theirs.
// A Texture owns its pixels on the CPU and a copy of them on the GPU. Copying a Texture makes an independent
// one, so the copy uploads its pixels again: that is deliberate, and the loader counts uploads to keep them rare.
#pragma once
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

inline int& UploadCount()
{
    static int count = 0;
    return count;
}

inline std::uint32_t Upload(const std::vector<std::uint8_t>& pixels)
{
    // Stands in for a staging copy to the GPU: the expensive part.
    static std::uint32_t next = 1;
    ++UploadCount();
    return pixels.empty() ? 0u : next++;
}

class Texture
{
public:
    Texture(std::string name, std::vector<std::uint8_t> pixels)
        : name_{std::move(name)}, pixels_{std::move(pixels)}, gpu_{Upload(pixels_)}
    {
    }

    // A copy is a second texture: it needs its own GPU copy.
    Texture(const Texture& other)
        : name_{other.name_}, pixels_{other.pixels_}, gpu_{Upload(pixels_)}
    {
    }

    Texture& operator=(const Texture& other)
    {
        if (this != &other)
        {
            name_ = other.name_;
            pixels_ = other.pixels_;
            gpu_ = Upload(pixels_);
        }
        return *this;
    }

    // A move hands over the pixels and the GPU copy: nothing is uploaded, and nothing can throw.
    Texture(Texture&& other) noexcept
        : name_{std::move(other.name_)}, pixels_{std::move(other.pixels_)}, gpu_{other.gpu_}
    {
        other.gpu_ = 0;
    }

    Texture& operator=(Texture&& other) noexcept
    {
        if (this != &other)
        {
            name_ = std::move(other.name_);
            pixels_ = std::move(other.pixels_);
            gpu_ = other.gpu_;
            other.gpu_ = 0;
        }
        return *this;
    }

    const std::string& Name() const { return name_; }
    std::uint32_t GpuId() const { return gpu_; }

private:
    std::string name_;
    std::vector<std::uint8_t> pixels_;
    std::uint32_t gpu_ = 0;
};
