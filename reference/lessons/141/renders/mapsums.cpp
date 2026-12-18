// Lesson 141, App B's map on the CPU: facts the page states about it (Steps 7, 16, 17, 19).
// MakeMap's sums as App B's answer makes them; the variants b10 and b11 (their sums not divided);
// the map's pdf toward the sun against the cosine pdf over the sunlit region the checks read (weights.comp's camera).
// Built with cl and run: python mapsums.py <your course folder> > mapsums.out
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

constexpr float    kPi = 3.14159265358979f;
constexpr uint32_t kW = 256u, kH = 128u;
const glm::vec3 kGround{0.20f, 0.17f, 0.14f}, kHorizon{1.00f, 0.62f, 0.35f}, kZenith{0.10f, 0.20f, 0.50f};
const glm::vec3 kSun = glm::normalize(glm::vec3{-0.90f, 0.20f, 0.30f});
constexpr float kSunCos = 0.9962f;
const glm::vec3 kSunLight{100.f, 75.f, 45.f};
const glm::vec3 kLum{0.2126f, 0.7152f, 0.0722f};

glm::vec3 Sky(const glm::vec3& d)
{
    glm::vec3 light = d.y < 0.f ? kGround : glm::mix(kHorizon, kZenith, std::sqrt(d.y));
    if (glm::dot(d, kSun) > kSunCos)
        light += kSunLight;
    return light;
}

// weights.comp's search by halves: the first entry above u, or the last.
uint32_t Find(const std::vector<double>& cdf, size_t at, uint32_t n, double u)
{
    uint32_t low = 0u;
    for (uint32_t step = n / 2u; step > 0u; step /= 2u)
        if (cdf[at + low + step - 1u] <= u)
            low += step;
    return low;
}

int main()
{
    std::printf("the sun: cos %.4f is %.2f degrees from its centre, so %.2f degrees across\n", kSunCos,
                std::acos(kSunCos) * 180.0 / kPi, 2.0 * std::acos(kSunCos) * 180.0 / kPi);

    std::vector<float>  rows(kW * kH);      // as the app stores them: float, then divided
    std::vector<double> raw(kW * kH), rowTotal(kH), weight(kW * kH);
    int    sunTexels = 0, sunRowMin = kH, sunRowMax = -1, sunColMin = kW, sunColMax = -1;
    double total = 0.0, sunWeight = 0.0;
    for (uint32_t row = 0; row < kH; ++row)
    {
        const float theta   = kPi * (static_cast<float>(row) + 0.5f) / static_cast<float>(kH);
        double      running = 0.0;
        for (uint32_t column = 0; column < kW; ++column)
        {
            const float     phi = 2.f * kPi * (static_cast<float>(column) + 0.5f) / static_cast<float>(kW);
            const glm::vec3 d{std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi)};
            const float     w = glm::dot(Sky(d), kLum) * std::sin(theta);
            weight[row * kW + column] = w;
            if (glm::dot(d, kSun) > kSunCos)
            {
                ++sunTexels; sunWeight += w;
                sunRowMin = std::min<int>(sunRowMin, row); sunRowMax = std::max<int>(sunRowMax, row);
                sunColMin = std::min<int>(sunColMin, column); sunColMax = std::max<int>(sunColMax, column);
            }
            running += w;
            raw[row * kW + column]  = running;
            rows[row * kW + column] = static_cast<float>(running);
        }
        rowTotal[row] = running;
        total += running;
        for (uint32_t column = 0; column < kW; ++column)
            rows[row * kW + column] = static_cast<float>(rows[row * kW + column] / running);
    }
    std::printf("the sun's texels: %d, rows %d to %d, columns %d to %d, %.4f of the map's weight; the map's total %.1f\n",
                sunTexels, sunRowMin, sunRowMax, sunColMin, sunColMax, sunWeight / total, total);

    int notOne = 0;
    for (uint32_t row = 0; row < kH; ++row)
        if (rows[row * kW + kW - 1u] != 1.0f)
        {
            ++notOne;
            std::printf("MakeMap's row %u ends %.9g, not 1 (one float step below: %s)\n", row, rows[row * kW + kW - 1u],
                        std::nextafter(1.0f, 0.0f) == rows[row * kW + kW - 1u] ? "yes" : "no");
        }
    std::printf("MakeMap's rows whose last entry is not exactly 1: %d of %u\n", notOne, kH);

    // The marginal as MakeMap makes it: the rows' totals summed in order, in double, over the map's total (summed in
    // the same order), stored as float.
    double marginalRunning = 0.0;
    for (uint32_t row = 0; row < kH; ++row) marginalRunning += rowTotal[row];
    const float marginalLast = static_cast<float>(marginalRunning / total);
    std::printf("MakeMap's marginal ends %.9g (exactly 1: %s)\n", marginalLast, marginalLast == 1.0f ? "yes" : "no");

    // b11: the marginal's running sum, not over the total.
    std::vector<double> marginal(kH);
    double              m = 0.0;
    for (uint32_t row = 0; row < kH; ++row) marginal[row] = (m += rowTotal[row]);
    std::printf("b11, the marginal not over the total: entries %.4f, %.4f, ..., %.1f; rows a number in [0, 1) can draw: ",
                marginal[0], marginal[1], marginal[kH - 1]);
    std::printf("%u and %u\n", Find(marginal, 0, kH, 0.0), Find(marginal, 0, kH, std::nextafter(1.0, 0.0)));

    // b10: each row's running sum, not over its total.
    double firstMin = 1e9, firstMax = 0.0, totMin = 1e9, totMax = 0.0;
    int    below1 = 0;
    uint32_t reachMax = 0u;   // the furthest column a number in [0, 1) reaches, over the rows whose total is above 1
    for (uint32_t row = 0; row < kH; ++row)
    {
        firstMin = std::min(firstMin, raw[row * kW]); firstMax = std::max(firstMax, raw[row * kW]);
        totMin = std::min(totMin, rowTotal[row]); totMax = std::max(totMax, rowTotal[row]);
        if (rowTotal[row] < 1.0) ++below1;
        else reachMax = std::max(reachMax, Find(raw, row * kW, kW, std::nextafter(1.0, 0.0)));
    }
    std::printf("b10, the rows not over their totals: first entries %.4f to %.4f; row totals %.3f to %.1f, %d rows below 1\n",
                firstMin, firstMax, totMin, totMax, below1);
    uint32_t sunReach = 0u;
    for (int row = sunRowMin; row <= sunRowMax; ++row)
        sunReach = std::max(sunReach, Find(raw, row * kW, kW, std::nextafter(1.0, 0.0)));
    std::printf("b10: in a row whose total is above 1, a number in [0, 1) reaches column %u at most; in the sun's rows, %u\n",
                reachMax, sunReach);

    // The map's pdf toward the sun (PdfMap: the texel's weight / total x W x H / (2 pi^2 sin theta)), over the sunlit
    // region the checks read, (48, 96) to (80, 144) of a 256 x 256 panel, against the cosine pdf, cos / pi.
    const glm::vec3 eye{0.f, 0.f, 4.f};
    double rMin = 1e9, rMax = 0.0, pSun = 0.0;
    std::vector<double> ratios;
    for (uint32_t y = 96; y < 144; ++y)
        for (uint32_t x = 48; x < 80; ++x)
        {
            const glm::vec2 s = (glm::vec2(x, y) + 0.5f) / glm::vec2(256.f, 256.f) * 2.f - 1.f;
            const glm::vec3 ray = glm::normalize(glm::vec3(s.x * 0.32f, -s.y * 0.32f, -1.f));
            const float b = glm::dot(eye, ray), c = glm::dot(eye, eye) - 1.f;
            if (b * b - c < 0.f) continue;
            const glm::vec3 n = glm::normalize(eye + (-b - std::sqrt(b * b - c)) * ray);
            const float cosSun = glm::dot(n, kSun);
            if (cosSun <= 0.f) continue;
            const float    sinTheta = std::sqrt(std::max(0.f, 1.f - kSun.y * kSun.y));
            const float    theta = std::acos(kSun.y), phi0 = std::atan2(kSun.z, kSun.x);
            const float    phi = phi0 < 0.f ? phi0 + 2.f * kPi : phi0;
            const uint32_t texel = std::min(uint32_t(theta / kPi * kH), kH - 1u) * kW + std::min(uint32_t(phi / (2.f * kPi) * kW), kW - 1u);
            pSun = weight[texel] / total * double(kW * kH) / (2.0 * kPi * kPi * sinTheta);
            ratios.push_back(pSun / (cosSun / kPi));
        }
    std::sort(ratios.begin(), ratios.end());
    std::printf("the map's pdf at the sun's centre: %.2f per steradian; the cosine pdf at most 1 / pi = %.3f, so at least %.0f times\n",
                pSun, 1.0 / kPi, pSun * kPi);
    std::printf("over the sunlit region's %zu lit pixels, the map's pdf over the cosine's: %.0f to %.0f, median %.0f\n",
                ratios.size(), ratios.front(), ratios.back(), ratios[ratios.size() / 2]);
}
