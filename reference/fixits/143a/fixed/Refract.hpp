// A colleague's refraction by Snell's law, as Lesson 143's glass needs it, for the CPU side of their renderer. The
// surface is given by its outward normal, the way their intersection code returns it.
#pragma once

#include <cmath>

namespace colleague
{

struct Vec { double x, y, z; };
inline Vec operator+(Vec a, Vec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec operator*(Vec a, double k) { return {a.x * k, a.y * k, a.z * k}; }
inline double Dot(Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// The direction d takes through a surface whose outward normal is n; eta is the index on d's side over the index on the
// far side. False when nothing passes: total internal reflection.
inline bool Refract(Vec d, Vec n, double eta, Vec& out)
{
    // The normal on d's side: coming from inside, the outward normal points the way d goes, and is turned round.
    const Vec facing = Dot(d, n) > 0.0 ? n * -1.0 : n;
    const double cosi = -Dot(d, facing);
    const double sint2 = eta * eta * (1.0 - cosi * cosi);
    if (sint2 >= 1.0) return false;
    const double cost = std::sqrt(1.0 - sint2);
    out = d * eta + facing * (eta * cosi - cost);
    return true;
}

} // namespace colleague
