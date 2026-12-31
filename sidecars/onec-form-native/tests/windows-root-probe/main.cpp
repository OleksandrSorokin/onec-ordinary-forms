#include "oof/cli/native_path.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
using oof::cli_native::tree_contains_by_identity;
using oof::cli_native::volume_root_for_equivalence;

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

fs::path io(const fs::path& path) {
#ifdef _WIN32
    auto name = fs::canonical(path).make_preferred().native();
    if (name.starts_with(LR"(\\?\)")) return fs::path(name);
    if (name.starts_with(LR"(\\)")) return fs::path(std::wstring(LR"(\\?\UNC\)") + name.substr(2));
    return fs::path(std::wstring(LR"(\\?\)") + name);
#else
    return fs::canonical(path);
#endif
}

int main() {
    try {
#ifdef _WIN32
        check(volume_root_for_equivalence(LR"(\\?\D:)") == fs::path(LR"(D:\)"), "drive root without slash");
        check(volume_root_for_equivalence(LR"(\\?\D:\)") == fs::path(LR"(D:\)"), "drive root with slash");
        check(volume_root_for_equivalence(LR"(\\?\UNC\server\share)") == fs::path(LR"(\\server\share\)"),
              "UNC share root");
        check(!volume_root_for_equivalence(LR"(\\?\D:\folder)"), "drive subfolder is not root");
        check(!volume_root_for_equivalence(LR"(\\?\UNC\server\share\folder)"), "UNC subfolder is not root");
#endif
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        const auto scratch = fs::temp_directory_path() / ("oof-native-root-probe-" + std::to_string(stamp));
        if (!fs::create_directory(scratch)) throw std::runtime_error("temp collision");
        struct Cleanup { fs::path path; ~Cleanup() { std::error_code ignored; fs::remove_all(path, ignored); } } cleanup{scratch};
        fs::create_directories(scratch / "input" / "nested");
        fs::create_directory(scratch / "sibling");
        const auto source = io(scratch / "input");
        const auto sibling = io(scratch / "sibling");
        check(!tree_contains_by_identity(source, sibling), "sibling tree must not be rejected");
        check(tree_contains_by_identity(source, io(scratch / "input" / "nested")), "nested target must reject");
        check(tree_contains_by_identity(source, source), "same target must reject");
#ifdef _WIN32
        for (auto p = source; ; p = p.parent_path()) {
            if (auto root = volume_root_for_equivalence(p)) {
                check(tree_contains_by_identity(io(*root), sibling), "volume root input must contain sibling");
                break;
            }
            if (p == p.parent_path()) throw std::runtime_error("no volume root detected");
        }
#endif
        std::cout << "PASS: native volume boundary and physical tree identity checks\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
