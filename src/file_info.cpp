#include "gassets/file_info.hpp"

#include "gassets/hash.hpp"

#include <fstream>
#include <iterator>

namespace gassets {

namespace {

void clear_error(std::error_code* error) {
    if (error != nullptr) {
        error->clear();
    }
}

void set_error(std::error_code* output, std::error_code value) {
    if (output != nullptr) {
        *output = value;
    }
}

std::uint64_t modified_tick(const std::filesystem::file_time_type& time) {
    return static_cast<std::uint64_t>(time.time_since_epoch().count());
}

} // namespace

std::optional<std::string> read_text_file(const std::filesystem::path& path,
                                          std::error_code* error) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        set_error(error, std::make_error_code(std::errc::no_such_file_or_directory));
        return std::nullopt;
    }

    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    clear_error(error);
    return text;
}

bool write_text_file(const std::filesystem::path& path, std::string_view text,
                     std::error_code* error) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        set_error(error, std::make_error_code(std::errc::permission_denied));
        return false;
    }

    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!file) {
        set_error(error, std::make_error_code(std::errc::io_error));
        return false;
    }

    clear_error(error);
    return true;
}

std::optional<std::uint64_t> hash_file(const std::filesystem::path& path, std::error_code* error) {
    std::optional<std::string> text = read_text_file(path, error);
    if (!text) {
        return std::nullopt;
    }
    return hash_text(*text);
}

std::optional<FileInfo> read_file_info(const std::filesystem::path& path, std::error_code* error) {
    std::error_code local_error;
    const bool exists = std::filesystem::exists(path, local_error);
    if (local_error || !exists) {
        set_error(error, local_error ? local_error
                                     : std::make_error_code(std::errc::no_such_file_or_directory));
        return std::nullopt;
    }

    FileInfo info;
    info.size = static_cast<std::uint64_t>(std::filesystem::file_size(path, local_error));
    if (local_error) {
        set_error(error, local_error);
        return std::nullopt;
    }

    info.modified_tick = modified_tick(std::filesystem::last_write_time(path, local_error));
    if (local_error) {
        set_error(error, local_error);
        return std::nullopt;
    }

    std::optional<std::uint64_t> content_hash = hash_file(path, &local_error);
    if (!content_hash) {
        set_error(error, local_error);
        return std::nullopt;
    }
    info.content_hash = *content_hash;

    clear_error(error);
    return info;
}

} // namespace gassets
