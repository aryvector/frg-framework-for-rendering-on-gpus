/**
 * @file    Png.hpp
 * @brief   Writing and reading 8-bit RGBA PNG files. Shipped ready-made: no lesson writes it. The framework writes every
 *          capture with WritePng; an app that is given a picture reads it with ReadPng.
 * @details WritePng has no dependencies: stored (uncompressed) deflate blocks, CRC-32 and Adler-32 computed here, so the
 *          files are larger than a compressing writer's, and that is the only difference. ReadPng wraps stb_image
 *          (frg/third_party/stb_image.h, public domain), compiled static and PNG-only, so it cannot clash with anything.
 */
#pragma once

#ifndef FRG_STB_IMAGE_INCLUDED
#define FRG_STB_IMAGE_INCLUDED
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include <stb_image.h>
#endif

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace FRG::Common
{

inline uint32_t PngCrc(const uint8_t* data, size_t n, uint32_t c = 0xffffffffu)
{
    for (size_t i = 0; i < n; ++i) { c ^= data[i]; for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u))); }
    return c;
}

/// Writes @p rgba — @p width x @p height pixels, 4 bytes each, rows top to bottom — to @p path. Returns false if the file
/// could not be written, or if @p rgba is not exactly width x height x 4 bytes.
inline bool WritePng(const std::filesystem::path& path, const std::vector<uint8_t>& rgba, uint32_t width, uint32_t height)
{
    if (rgba.size() != size_t(width) * height * 4u) return false;
    std::vector<uint8_t> raw;
    raw.reserve(size_t(height) * (size_t(width) * 4u + 1u));
    for (uint32_t y = 0; y < height; ++y) {                       // each row: filter type 0, then its pixels
        raw.push_back(0);
        raw.insert(raw.end(), rgba.begin() + std::ptrdiff_t(size_t(y) * width * 4u), rgba.begin() + std::ptrdiff_t(size_t(y + 1) * width * 4u));
    }
    std::vector<uint8_t> z{0x78, 0x01};                             // zlib header: deflate, no compression
    uint32_t a = 1, b = 0;
    for (uint8_t c : raw) { a = (a + c) % 65521u; b = (b + a) % 65521u; }
    for (size_t at = 0; at < raw.size();) {                          // stored blocks of at most 65,535 bytes
        const size_t n = std::min<size_t>(65535u, raw.size() - at);
        z.push_back(at + n == raw.size() ? 1 : 0);
        z.push_back(uint8_t(n)); z.push_back(uint8_t(n >> 8)); z.push_back(uint8_t(~n)); z.push_back(uint8_t(~n >> 8));
        z.insert(z.end(), raw.begin() + std::ptrdiff_t(at), raw.begin() + std::ptrdiff_t(at + n));
        at += n;
    }
    const uint32_t adler = (b << 16) | a;
    for (int s = 24; s >= 0; s -= 8) z.push_back(uint8_t(adler >> s));
    std::ofstream out(path, std::ios::binary);
    if (!out) return false;
    const auto be = [&](uint32_t v) { const uint8_t q[4] = {uint8_t(v >> 24), uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; out.write(reinterpret_cast<const char*>(q), 4); };
    const auto chunk = [&](const char* type, const std::vector<uint8_t>& data) {
        be(uint32_t(data.size())); out.write(type, 4); out.write(reinterpret_cast<const char*>(data.data()), std::streamsize(data.size()));
        uint32_t c = PngCrc(reinterpret_cast<const uint8_t*>(type), 4); c = PngCrc(data.data(), data.size(), c); be(c ^ 0xffffffffu);
    };
    out.write("\x89PNG\r\n\x1a\n", 8);
    const std::vector<uint8_t> ihdr{uint8_t(width >> 24), uint8_t(width >> 16), uint8_t(width >> 8), uint8_t(width),
                                    uint8_t(height >> 24), uint8_t(height >> 16), uint8_t(height >> 8), uint8_t(height), 8, 6, 0, 0, 0};
    chunk("IHDR", ihdr); chunk("IDAT", z); chunk("IEND", {});
    return bool(out);
}

/// A picture read from a file: @p width x @p height pixels, 4 bytes each (R, G, B, A), rows top to bottom.
struct Picture final
{
    uint32_t             width{0u};
    uint32_t             height{0u};
    std::vector<uint8_t> rgba;
};

/// Reads @p path as 8-bit RGBA, whatever channels the file has. Returns false if it cannot be read or is not a PNG.
inline bool ReadPng(const std::filesystem::path& path, Picture& out)
{
    int w = 0, h = 0, channels = 0;
    unsigned char* pixels = stbi_load(path.string().c_str(), &w, &h, &channels, 4);
    if (!pixels) return false;
    out.width = uint32_t(w); out.height = uint32_t(h);
    out.rgba.assign(pixels, pixels + size_t(w) * size_t(h) * 4u);
    stbi_image_free(pixels);
    return true;
}

} // namespace FRG::Common
