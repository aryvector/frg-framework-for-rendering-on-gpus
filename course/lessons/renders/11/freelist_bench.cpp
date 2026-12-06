// The same free list twice: ranges in a std::vector (flat) and in a std::list (linked nodes).
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <list>
#include <optional>
#include <random>
#include <vector>
struct Range { uint64_t offset, size; };
template <class C> struct Free {
    C r;
    std::optional<uint64_t> Take(uint64_t size, uint64_t align) {
        for (auto it = r.begin(); it != r.end(); ++it) {
            uint64_t s = (it->offset + align - 1) / align * align, pad = s - it->offset;
            if (pad + size > it->size) continue;
            uint64_t after = it->size - pad - size;
            if (pad) { it->size = pad; if (after) r.insert(std::next(it), Range{s + size, after}); }
            else if (after) { it->offset = s + size; it->size = after; }
            else r.erase(it);
            return s;
        }
        return std::nullopt;
    }
    void Give(uint64_t off, uint64_t size) {
        auto it = r.begin(); while (it != r.end() && it->offset < off) ++it;
        it = r.insert(it, Range{off, size});
        if (auto n = std::next(it); n != r.end() && it->offset + it->size == n->offset) { it->size += n->size; r.erase(n); }
        if (it != r.begin()) { auto p = std::prev(it); if (p->offset + p->size == it->offset) { p->size += it->size; r.erase(it); } }
    }
};
template <class C> double Run(int holes, int ops, uint64_t ask) {
    Free<C> f; f.r.push_back(Range{0, uint64_t(1) << 40});
    std::vector<uint64_t> live;
    for (int i = 0; i < 2 * holes; ++i) live.push_back(*f.Take(256, 256));
    for (int i = 0; i < 2 * holes; i += 2) f.Give(live[i], 256);          // every other one freed: holes free ranges
    std::mt19937 rng(1); std::vector<uint64_t> taken;
    auto t0 = std::chrono::steady_clock::now();
    for (int i = 0; i < ops; ++i) {
        if (taken.empty() || rng() % 2) { if (auto o = f.Take(ask, 256)) taken.push_back(*o); }
        else { size_t k = rng() % taken.size(); f.Give(taken[k], ask); taken[k] = taken.back(); taken.pop_back(); }
    }
    auto t1 = std::chrono::steady_clock::now();
    volatile size_t keep = f.r.size(); (void)keep;
    return std::chrono::duration<double, std::nano>(t1 - t0).count() / ops;
}
int main() {
    for (int holes : {16, 256, 4096}) {
        for (uint64_t ask : {256u, 512u}) {
            double best[2] = {1e30, 1e30};
            for (int rep = 0; rep < 5; ++rep) { best[0] = std::min(best[0], Run<std::vector<Range>>(holes, 20000, ask)); best[1] = std::min(best[1], Run<std::list<Range>>(holes, 20000, ask)); }
            std::printf("%5d holes of 256, asking %3d: vector %8.1f ns per operation, list %8.1f ns\n", holes, int(ask), best[0], best[1]);
        }
    }
}
