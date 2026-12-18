#pragma once
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>

// SDL paths are UTF-8 even when Windows uses a different local code page.
inline std::filesystem::path utf8Path(std::string_view text) {
    std::u8string bytes(text.size(), u8'\0');
    if (!text.empty())
        std::memcpy(bytes.data(), text.data(), text.size());
    return std::filesystem::path(bytes);
}
