#include "../src/mix.h"
#include <cstdio>
#include <cstdlib>

using namespace mixedbrush;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::fprintf(stderr, "error: line %d: %s\n", __LINE__, #condition); \
            std::exit(1);                                                       \
        }                                                                       \
    } while (false)

void finds_dots_again() {
    Dots dots;
    CHECK(dots.find(0, 0, 0) == -1);
    dots.set({{-4, 2, 7}, {0, 0, 3}, {4, 2, 5}, {4, -2, 9}});
    CHECK(dots.find(1, 0, 0) == 3);
    CHECK(dots.find(1, 0.004f, -0.004f) == 3);  // rounding of large coordinates
    CHECK(dots.find(0, 4, -2) == 9);            // the first dot left the map, so all others moved up
    CHECK(dots.find(99, -4, 2) == 7);
    CHECK(dots.find(2, 4, 0) == -1);
    dots.set({{1, 1, 2}});
    CHECK(dots.find(5, 0, 0) == -1 && dots.find(5, 1, 1) == 2);
    dots.clear();
    CHECK(dots.size() == 0 && dots.find(0, 1, 1) == -1);
}
void rolls_every_kind() {
    std::mt19937 random(1);
    const std::vector<int> kinds{2, 5, 11};
    int seen[12]{};
    for (int i = 0; i < 3000; ++i) {
        const int kind = roll(kinds, random);
        CHECK(contains(kinds, kind));
        ++seen[kind];
    }
    for (const int kind : kinds) CHECK(seen[kind] > 800);
    CHECK(!contains(kinds, 3));
}

int main() {
    finds_dots_again();
    rolls_every_kind();
    std::puts("info: all checks passed");
}
