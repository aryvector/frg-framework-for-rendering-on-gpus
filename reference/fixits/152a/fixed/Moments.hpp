// A colleague's per-pixel history, as Lesson 152's shader keeps it: a running mean of the estimates and a running mean
// of their squares, alpha = max(1 / (n + 1), 0.2), and the variance worked out from the two.
#pragma once

#include <algorithm>

namespace colleague
{

struct Moments
{
    float mean = 0.0f, square = 0.0f, n = 0.0f;

    void Add(float x)
    {
        const float alpha = std::max(1.0f / (n + 1.0f), 0.2f);
        mean += (x - mean) * alpha;
        square += (x * x - square) * alpha;
        n += 1.0f;
    }

    // How far the estimates scatter: the mean of the squares less the square of the mean, at least 0.
    float Variance() const { return std::max(square - mean * mean, 0.0f); }
};

} // namespace colleague
