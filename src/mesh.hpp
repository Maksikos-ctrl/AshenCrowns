#pragma once
#include <array>
#include <vector>
#include <string>
#include <cstdint>
namespace relic {
struct Vertex {
    double x = 0, y = 0, z = 0, u = 0, v = 0;
};
struct Face {
    Vertex a, b, c;
    uint32_t pigment;
};
struct Mesh {
    std::vector<Face> faces;
    std::string texture;
    explicit Mesh(const std::string&);
};
} // namespace relic
