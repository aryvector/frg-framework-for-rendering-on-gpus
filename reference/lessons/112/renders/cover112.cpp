// Lesson 112, App A, worked out apart from the app: the 200 boats as the README makes them, the reference with the
// band 10 u times the sum of the terms' sizes (the page's) and with 5 u (rounding to nearest, which no shader here is
// promised), how near the seeded boats come to a plane, and which boats' discs lie on a checked boat's middle pixel.
// Run by cover112.py.
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <array>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace FRG;
struct Boat { glm::vec3 centre; float radius; };
enum Should { Keep, Cull, Either };

static glm::vec4 Plane(const glm::vec4& row) { return row / glm::length(glm::vec3(row)); }

static Should Ref(const Boat& b, const std::array<glm::vec4, 6>& planes, double k, double* worst)
{
    const double u = 1.0 / 16777216.0;
    bool inside = true;
    for (const glm::vec4& q : planes)
    {
        const double t[5] = {double(q.x) * b.centre.x, double(q.y) * b.centre.y, double(q.z) * b.centre.z, double(q.w),
                             double(b.radius)};
        double m = 0, s = 0;
        for (double x : t) { m += x; s += std::fabs(x); }
        const double ratio = std::fabs(m) / (u * s);   // the margin in units of u times the size
        if (worst && ratio < *worst) *worst = ratio;
        if (m < -k * u * s) return Cull;
        if (m <= k * u * s) inside = false;
    }
    return inside ? Keep : Either;
}

int main()
{
    const glm::vec3 lamp{0.f, 4.f, 34.f};
    const glm::mat4 camera = Common::Perspective(glm::radians(50.f), 1.6f, 1.f, 64.f) *
                             Common::LookAt(lamp, lamp + glm::vec3(0.f, 0.f, -1.f));
    const glm::mat4 rows = glm::transpose(camera);
    const std::array<glm::vec4, 6> planes{Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                                          Plane(rows[3] - rows[1]), Plane(rows[2]), Plane(rows[3] - rows[2])};
    std::vector<Boat> boats{{{-27.f, 0.f, 0.f}, 0.f},  {{0.f, 4.f, 33.4f}, 0.3f}, {{6.f, 30.f, 4.f}, 1.5f},
                            {{34.f, 0.f, -10.f}, 1.f}, {{0.f, 0.f, -32.f}, 1.f},  {{0.f, 0.f, 38.f}, 1.f},
                            {{-19.1f, 0.f, 10.f}, 1.f}, {{-36.f, 0.f, 20.f}, 1.f}, {{0.f, 0.f, 0.f}, 1.2f},
                            {{-6.f, 0.f, -8.f}, 1.f}};
    const glm::vec4& l = planes[0];
    const glm::vec3& c = boats[0].centre;
    boats[0].radius = float(-(double(l.x) * c.x + double(l.y) * c.y + double(l.z) * c.z + double(l.w)));
    Common::CpuRandom random(112u);
    while (boats.size() < 200u)
    {
        const float x = random.Range(-38.f, 38.f), z = random.Range(-38.f, 38.f);
        boats.push_back({{x, 0.f, z}, random.Range(0.5f, 1.3f)});
    }
    int n5[3] = {}, n10[3] = {}, changed = 0;
    double worstSeeded = 1e300;
    std::vector<Should> verdict;
    for (size_t i = 0; i < boats.size(); ++i)
    {
        double w = 1e300;
        const Should a = Ref(boats[i], planes, 5.0, &w), b = Ref(boats[i], planes, 10.0, nullptr);
        ++n5[a]; ++n10[b];
        verdict.push_back(b);
        if (a != b) { ++changed; std::printf("boat %zu: 5 u gives %d, 10 u gives %d\n", i, a, b); }
        if (i != 0 && w < worstSeeded) worstSeeded = w;
    }
    std::printf("band 10 u: keep %d, cull %d, either %d\n", n10[Keep], n10[Cull], n10[Either]);
    std::printf("band  5 u: keep %d, cull %d, either %d\n", n5[Keep], n5[Cull], n5[Either]);
    std::printf("boats whose verdict differs between the two bands: %d\n", changed);
    std::printf("boats 1 to 199: the least |margin| on any plane is %.0f u times the terms' sizes\n", worstSeeded);
    // The checked boats' middle pixels, and every other boat whose disc (radius max(r, 0.5) units, 6.4 pixels a unit)
    // holds that pixel's centre. Instance k is boat 199 - k: a lower number is drawn later, on top.
    const char* names[] = {"keep", "cull", "either"};
    const int checked[] = {0, 1, 2, 3, 4, 6, 7, 8, 9};
    int found = 0;
    for (int i : checked)
    {
        const float px = std::floor((boats[i].centre.x + 40.f) * 6.4f) + 0.5f;
        const float pz = std::floor((boats[i].centre.z + 40.f) * 6.4f) + 0.5f;
        for (size_t j = 0; j < boats.size(); ++j)
        {
            if (int(j) == i) continue;
            const float size = std::max(boats[j].radius, 0.5f) * 6.4f;
            const float dx = px - (boats[j].centre.x + 40.f) * 6.4f, dz = pz - (boats[j].centre.z + 40.f) * 6.4f;
            const float d = std::sqrt(dx * dx + dz * dz);
            if (d > size) continue;
            ++found;
            std::printf("boat %zu at (%.3f, %.3f), radius %.3f (%s): its disc, %.2f pixels, holds boat %d's middle (%s), "
                        "%.2f pixels away; it is drawn %s boat %d\n", j, boats[j].centre.x, boats[j].centre.z,
                        boats[j].radius, names[verdict[j]], size, i, names[verdict[size_t(i)]], d,
                        int(j) < i ? "over" : "under", i);
        }
    }
    std::printf("discs of other boats on a checked boat's middle pixel: %d\n", found);
    return 0;
}
