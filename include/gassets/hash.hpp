#pragma once

#include <cstdint>
#include <string_view>

namespace gassets {

std::uint64_t hash_text(std::string_view text);

} // namespace gassets
