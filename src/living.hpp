#pragma once
#include <array>
namespace ashen {
constexpr int perTown = 12, residents = 60 * perTown;
struct Trek {
    double x = 0, z = 0, yaw = 0, clock = 8, metres = 0, next = 52, campX = 0, campZ = 0;
    int home = -1, goal = -1, incidents = 0, meeting = 0, camps = 0, restUntil = 0, days = 0;
    bool mounted = false;
    std::array<int, residents> affinity{}, lastHelp{};
    bool valid() const;
};
} // namespace ashen
