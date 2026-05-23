#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <system_error>

namespace gassets {

struct FileInfo {
    std::uint64_t size = 0;
    std::uint64_t modified_tick = 0;
    std::uint64_t content_hash = 0;
};

std::optional<FileInfo> read_file_info(const std::filesystem::path& path,
                                       std::error_code* error = nullptr);
std::optional<std::uint64_t> hash_file(const std::filesystem::path& path,
                                       std::error_code* error = nullptr);
std::optional<std::string> read_text_file(const std::filesystem::path& path,
                                          std::error_code* error = nullptr);
bool write_text_file(const std::filesystem::path& path, std::string_view text,
                     std::error_code* error = nullptr);

} // namespace gassets
