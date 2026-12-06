// A colleague's CPU copy of Lesson 137's lobe sampling: a glossy floor, a normalised Phong lobe with exponent n and
// reflectance rho, under a sky of radiance cos(theta), seen straight down. A direction is drawn from the lobe,
// cos(theta) = u^(1 / (n + 1)), and its sample is f x L_i x cos(theta) / pdf. The draws are evenly spaced instead of
// random, so the answer comes out the same every run.
#pragma once

#include <cmath>

namespace colleague
{

constexpr double kPi = 3.14159265358979323846;

// The BRDF: rho (n + 2) / (2 pi) cos(alpha)^n; looking straight down, alpha is theta.
inline double Brdf(double rho, double n, double cosTheta) { return rho * (n + 2.0) / (2.0 * kPi) * std::pow(cosTheta, n); }

// How likely the lobe draws a direction: cos(theta)^n, normalised over the hemisphere.
inline double LobePdf(double n, double cosTheta) { return (n + 1.0) / (2.0 * kPi) * std::pow(cosTheta, n); }

// The average of `draws` samples, every direction from the lobe.
inline double Estimate(double rho, double n, int draws)
{
    double sum = 0.0;
    for (int i = 0; i < draws; ++i)
    {
        const double u = (i + 0.5) / draws;
        const double cosTheta = std::pow(u, 1.0 / (n + 1.0));
        const double incoming = cosTheta;                       // the sky
        sum += Brdf(rho, n, cosTheta) * incoming * cosTheta / LobePdf(n, cosTheta);
    }
    return sum / draws;
}

} // namespace colleague
