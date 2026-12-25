#pragma once
#include <array>
namespace crown {
constexpr int grid = 11, size = 121, kinds = 45;
struct Lot {
    int kind = 0, ready = 0;
};
struct District {
    std::array<Lot, size> lots{};
    bool connected(int tile) const;
};
struct Regiment {
    int men = 160, target = -1, due = 0, peace = 0, wins = 0;
};
struct Domain {
    std::array<District, 60> towns{};
    std::array<Regiment, 12> armies{};
    int battles = 0;
    bool valid() const;
    void seed();
};
inline int cost(int id) {
    return id == 1 ? 4 : 22 + ((id - 2) % 6) * 9 + ((id - 2) / 6) * 7;
}
inline int days(int id) {
    return id == 1 ? 0 : 8 + id % 6 * 4 + (id - 2) / 6 * 2;
}
} // namespace crown
