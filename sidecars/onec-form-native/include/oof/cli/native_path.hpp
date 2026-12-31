#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace oof::cli_native {
namespace fs = std::filesystem;

// MSVC treats the extended name prefix as a root-name, not the drive or
// share root. Iterating parent_path() can therefore reach \\?\D: or
// \\?\UNC\server, neither a filesystem directory. The actual root is
// short enough to compare through the ordinary Win32 spelling.
inline std::optional<fs::path> volume_root_for_equivalence(const fs::path& path) {
#ifdef _WIN32
    const auto name = fs::path(path).make_preferred().native();
    constexpr std::wstring_view prefix = LR"(\\?\)";
    constexpr std::wstring_view unc = LR"(\\?\UNC\)";
    if (name.starts_with(unc)) {
        const auto server_end = name.find(L'\\', unc.size());
        if (server_end != std::wstring::npos && server_end > unc.size() &&
            server_end + 1 < name.size()) {
            const auto share_end = name.find(L'\\', server_end + 1);
            if (share_end == std::wstring::npos || share_end + 1 == name.size()) {
                auto root = std::wstring(L"\\\\") + name.substr(unc.size());
                if (root.back() != L'\\') root.push_back(L'\\');
                return fs::path(root);
            }
        }
    } else if (name.starts_with(prefix)) {
        const auto tail = name.substr(prefix.size());
        if ((tail.size() == 2 || (tail.size() == 3 && tail[2] == L'\\')) &&
            ((tail[0] >= L'A' && tail[0] <= L'Z') || (tail[0] >= L'a' && tail[0] <= L'z')) &&
            tail[1] == L':') {
            return fs::path(tail.substr(0, 2) + L"\\");
        }
    }
#else
    (void)path;
#endif
    return std::nullopt;
}

// Check every physical ancestor, with the genuine filesystem root as the
// stopping condition. Never swallow an identity-check error.
inline bool tree_contains_by_identity(const fs::path& root, const fs::path& output_parent) {
    const auto input_volume = volume_root_for_equivalence(root);
    for (auto ancestor = output_parent; ; ancestor = ancestor.parent_path()) {
        const auto volume = volume_root_for_equivalence(ancestor);
        if (fs::equivalent(input_volume.value_or(root), volume.value_or(ancestor))) return true;
        if (volume || ancestor == ancestor.parent_path()) return false;
    }
}

} // namespace oof::cli_native
