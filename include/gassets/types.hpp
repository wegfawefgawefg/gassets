#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace gassets {

using AssetId = std::uint64_t;
using AssetTypeId = std::uint64_t;
using RootId = std::uint64_t;

constexpr AssetId invalid_asset_id = 0;
constexpr AssetTypeId invalid_asset_type_id = 0;
constexpr RootId invalid_root_id = 0;

enum class DiagnosticSeverity : std::uint8_t {
    Info,
    Warning,
    Error,
};

struct SourceLocation {
    std::string source_name;
    int line = 0;
    int column = 0;
};

struct Diagnostic {
    DiagnosticSeverity severity = DiagnosticSeverity::Error;
    std::string code;
    std::string message;
    SourceLocation location;
    std::string related_key;
};

struct AssetRecord {
    AssetId id = invalid_asset_id;
    AssetTypeId type_id = invalid_asset_type_id;
    RootId root_id = invalid_root_id;
    std::string key;
    std::string type;
    std::string source;
    std::string metadata;
    std::vector<std::string> deps;
    std::vector<std::string> tags;
    bool virtual_asset = false;
    SourceLocation location;
};

struct AssetRoot {
    RootId id = invalid_root_id;
    std::string name;
    std::string path;
    std::string manifest_source;
    std::vector<AssetRecord> records;
};

struct OverrideRecord {
    std::string key;
    std::string previous_root;
    std::string winning_root;
};

struct ResolveReport {
    std::vector<Diagnostic> diagnostics;
    std::vector<OverrideRecord> overrides;

    bool ok() const;
};

std::string_view severity_name(DiagnosticSeverity severity);

} // namespace gassets
