// Which kind of scenery belongs to which dot of the brush.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace mixedbrush {
// A dot of the brush pattern, measured from the middle of the brush.
struct Dot {
    float x = 0, z = 0;
    int kind = -1;
};
// The game calculates the dots again in every frame, relative to the pointer. A dot keeps its kind as long as it
// stays at its place in the brush, so the preview does not flicker and the brush plants what the preview shows.
class Dots {
public:
    static constexpr float tolerance = 0.05f;
    void clear() {
        dots_.clear();
        by_x_.clear();
    }
    void set(std::vector<Dot> dots) {
        dots_ = std::move(dots);
        by_x_.clear();
    }
    size_t size() const { return dots_.size(); }
    // The kind of the dot at this place or -1. The index is only a hint that saves the search.
    int find(size_t index, float x, float z) {
        if (index < dots_.size() && same(dots_[index], x, z)) return dots_[index].kind;
        if (by_x_.empty() && !dots_.empty()) {
            by_x_ = dots_;
            std::sort(by_x_.begin(), by_x_.end(), [](const Dot& a, const Dot& b) { return a.x < b.x; });
        }
        auto dot = std::lower_bound(by_x_.begin(), by_x_.end(), x - tolerance, [](const Dot& a, float value) { return a.x < value; });
        for (; dot != by_x_.end() && dot->x <= x + tolerance; ++dot)
            if (same(*dot, x, z)) return dot->kind;
        return -1;
    }

private:
    static bool same(const Dot& dot, float x, float z) { return std::fabs(dot.x - x) <= tolerance && std::fabs(dot.z - z) <= tolerance; }
    std::vector<Dot> dots_, by_x_;
};

inline bool contains(const std::vector<int>& kinds, int kind) { return std::find(kinds.begin(), kinds.end(), kind) != kinds.end(); }
template <class Random> int roll(const std::vector<int>& kinds, Random& random) {
    return kinds[std::uniform_int_distribution<size_t>(0, kinds.size() - 1)(random)];
}
}
