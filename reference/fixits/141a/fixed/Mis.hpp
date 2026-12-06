// A colleague's MIS estimate, Lesson 141's on the CPU, with a different budget: for each estimate three directions from
// the lobe and one from the light, since the lobe's are cheaper in their renderer. A glossy floor, reflectance 0.5, a
// Phong lobe of exponent n, under a distant disc light of angular radius thetaMax around the zenith.
#pragma once

#include <cmath>
#include <cstdint>

namespace colleague
{

// Lesson 139's PCG: step the state, then permute it; a float from the top 24 bits.
inline uint32_t NextUint(uint32_t& s)
{
    s = s * 747796405u + 2891336453u;
    const uint32_t w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
    return (w >> 22u) ^ w;
}
inline float NextFloat(uint32_t& s) { return float(NextUint(s) >> 8u) * (1.0f / 16777216.0f); }

constexpr double kPi = 3.14159265358979;

struct Setting { double n; double cosMax; double emission; };

// f x L_i x cos(theta), and the two pdfs, all of cos(theta) alone: the camera looks straight down, so the lobe's axis is
// the normal, and the light is the cone around it.
inline double G(const Setting& k, double mu)
{
    const double f = 0.5 * (k.n + 2.0) / (2.0 * kPi) * std::pow(mu, k.n);
    return mu >= k.cosMax ? f * k.emission * mu : 0.0;
}
inline double PdfLobe(const Setting& k, double mu) { return (k.n + 1.0) / (2.0 * kPi) * std::pow(mu, k.n); }
inline double PdfLight(const Setting& k, double mu) { return mu >= k.cosMax ? 1.0 / (2.0 * kPi * (1.0 - k.cosMax)) : 0.0; }

// One estimate: three cos(theta)s from the lobe, one from the light, each weighed by the balance heuristic.
inline double Estimate(const Setting& k, uint32_t& state)
{
    constexpr int kLobeSamples = 3, kLightSamples = 1;
    double sum = 0.0;
    for (int i = 0; i < kLobeSamples + kLightSamples; ++i)
    {
        const double mu = i < kLobeSamples ? std::pow(1.0 - NextFloat(state), 1.0 / (k.n + 1.0))
                                           : k.cosMax + (1.0 - k.cosMax) * NextFloat(state);
        sum += G(k, mu) / (kLobeSamples * PdfLobe(k, mu) + kLightSamples * PdfLight(k, mu));   // each pdf times its count
    }
    return sum;
}

} // namespace colleague
