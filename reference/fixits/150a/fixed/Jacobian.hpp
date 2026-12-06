// A colleague's Jacobian for reusing a neighbour's sample point, as Lesson 150's shader needs it: how much larger the
// solid angle of a small patch around the point s is seen from here than from there. Points are {x, y, z}; the patch
// faces straight down, as the ceiling panel does, so cos phi at s is the drop over the distance.
#pragma once

#include <cmath>

namespace colleague
{

struct Point { double x, y, z; };

inline double Distance(Point a, Point b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }

// J = (cos phi_here / cos phi_there) x (d_there^2 / d_here^2), cos phi = drop / distance: a nearer point looks larger.
inline double Jacobian(Point here, Point there, Point s)
{
    const double dh = Distance(s, here), dt = Distance(s, there);
    const double cosHere = (s.y - here.y) / dh, cosThere = (s.y - there.y) / dt;
    return cosHere / cosThere * (dt * dt) / (dh * dh);         // there squared over here squared
}

} // namespace colleague
