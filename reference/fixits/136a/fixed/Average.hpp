// A colleague's pixel estimate, as Lesson 136 makes it: the average of N samples, and how far the samples spread, for
// the noise readout. One sample of Lesson 136's floor is cos(theta)^2 with cos(theta) uniform in [0, 1): mean 1/3.
#pragma once

#include <cmath>
#include <vector>

namespace colleague
{

struct Estimate
{
    double mean = 0.0;     // the pixel's value
    double spread = 0.0;   // the samples' standard deviation, estimated from the samples themselves
};

inline Estimate FromSamples(const std::vector<double>& samples)
{
    const double n = double(samples.size());
    double sum = 0.0;
    for (double s : samples) sum += s;
    const double mean = sum / n;                          // the mean of an average: divided by n
    double squares = 0.0;
    // n - 1 belongs here, on the spread: the samples' own mean is closer to them than the true mean is.
    for (double s : samples) squares += (s - sum / n) * (s - sum / n);
    return {mean, std::sqrt(squares / (n - 1.0))};
}

} // namespace colleague
