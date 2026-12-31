// Validate a stack using the exact game parser. No SDL or campaign assets required.
#include "studio.hpp"
#include <fstream>
#include <stdexcept>
#include <iostream>

int main(int argc, char** argv) {
    if (argc < 2 || argc > 17) {
        std::cerr << "usage: modcheck world.json [patch.json ...]\n";
        return 2;
    }
    try {
        std::vector<std::string> input;
        for (int i = 1; i < argc; ++i) {
            std::filesystem::path path(argv[i]);
            if (std::filesystem::is_symlink(path) || !std::filesystem::is_regular_file(path))
                throw std::runtime_error("expected a regular file");
            auto size = std::filesystem::file_size(path);
            if (size == 0 || size > 2097152)
                throw std::runtime_error("invalid file size");
            std::ifstream in(path, std::ios::binary);
            auto& text = input.emplace_back(size, ' ');
            if (!in.read(text.data(), size))
                throw std::runtime_error("incomplete read");
        }
        auto result = studio::compile(input);
        auto& world = *result.project;
        std::cout << "OK seed=" << world.seed << " provinces=" << world.places.size()
                  << " nodes=" << world.nodes.size() << " ships=" << world.ships
                  << " army=" << world.army << " vertices=" << world.mesh.size()
                  << " bytes=" << result.source.size() << '\n';
    } catch (const std::exception& e) {
        std::cerr << "Rejected: " << e.what() << '\n';
        return 1;
    }
}
