#pragma once

#include "gassets/types.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace gassets {

struct LoadManifestResult {
    AssetRoot root;
    std::vector<Diagnostic> diagnostics;

    bool ok() const;
};

LoadManifestResult load_manifest_string(std::string_view text, std::string source_name,
                                        std::string root_name, std::string root_path);
LoadManifestResult load_manifest_file(const std::filesystem::path& path, std::string root_name,
                                      std::string root_path);

std::string save_manifest_string(const AssetRoot& root);
bool save_manifest_file(const std::filesystem::path& path, const AssetRoot& root,
                        std::error_code* error = nullptr);

} // namespace gassets
