#pragma once
#include <vector>

// Province indices here are zero-based, like wards and towns.
struct Civic {
    int hunger = 0, crime = 0, tension = 0, revolt = 0, watch = 0, relief = 0, rank = 0;
};
struct Freight {
    int from, to, good, units, days, left;
    bool operator==(const Freight&) const = default;
};
namespace street {
enum Job { Grower, Smith, Vendor, Guard, Porter };
struct Citizen {
    double x, z;
    Job job;
    bool walking;
};
struct Scene {
    double hour = 12;
    int rank = 0, stalls = 1, watch = 0, cargo = -1;
    bool revolt = false, shortage = false;
};
double daylight(double hour);
bool marketOpen(double hour);
std::vector<Citizen> residents(const Scene&, int seed);
} // namespace street
