#include "gassets/registry.hpp"

#include "gassets/hash.hpp"

#include <algorithm>
#include <unordered_set>

namespace gassets {
namespace {

Diagnostic make_error(std::string code, std::string message, SourceLocation location,
                      std::string key = {}) {
    Diagnostic diagnostic;
    diagnostic.severity = DiagnosticSeverity::Error;
    diagnostic.code = std::move(code);
    diagnostic.message = std::move(message);
    diagnostic.location = std::move(location);
    diagnostic.related_key = std::move(key);
    return diagnostic;
}

Diagnostic make_warning(std::string code, std::string message, SourceLocation location,
                        std::string key = {}) {
    Diagnostic diagnostic =
        make_error(std::move(code), std::move(message), std::move(location), std::move(key));
    diagnostic.severity = DiagnosticSeverity::Warning;
    return diagnostic;
}

const AssetRoot* root_by_id(const std::vector<AssetRoot>& roots, RootId id) {
    for (const AssetRoot& root : roots) {
        if (root.id == id) {
            return &root;
        }
    }
    return nullptr;
}

std::string root_name_for(const std::vector<AssetRoot>& roots, RootId id) {
    const AssetRoot* root = root_by_id(roots, id);
    return root != nullptr ? root->name : std::string();
}

} // namespace

ResolveReport Registry::rebuild(std::vector<AssetRoot> roots) {
    root_list = std::move(roots);
    visible_records.clear();
    key_to_record.clear();
    id_to_record.clear();
    type_to_records.clear();
    root_to_records.clear();
    last_report = {};

    for (AssetRoot& root : root_list) {
        if (root.id == invalid_root_id) {
            root.id = hash_text(root.name);
        }

        for (AssetRecord& record : root.records) {
            record.root_id = root.id;
            if (record.id == invalid_asset_id) {
                record.id = hash_text(record.key);
            }
            if (record.type_id == invalid_asset_type_id) {
                record.type_id = hash_text(record.type);
            }
            if (record.location.source_name.empty()) {
                record.location.source_name = root.manifest_source;
            }

            auto existing = key_to_record.find(record.key);
            if (existing != key_to_record.end()) {
                AssetRecord& previous = visible_records[existing->second];
                last_report.overrides.push_back(OverrideRecord{
                    record.key, root_name_for(root_list, previous.root_id), root.name});
                last_report.diagnostics.push_back(
                    make_warning("asset-override", "asset record replaced by later root",
                                 record.location, record.key));

                previous = record;
                id_to_record[previous.id] = existing->second;
                continue;
            }

            const std::size_t index = visible_records.size();
            visible_records.push_back(record);
            key_to_record.emplace(visible_records.back().key, index);
            id_to_record.emplace(visible_records.back().id, index);
        }
    }

    for (std::size_t index = 0; index < visible_records.size(); ++index) {
        index_record(visible_records[index], index);
    }

    validate_dependencies(&last_report);
    return last_report;
}

void Registry::index_record(const AssetRecord& record, std::size_t record_index) {
    type_to_records[record.type_id].push_back(record_index);
    root_to_records[record.root_id].push_back(record_index);
}

void Registry::validate_dependencies(ResolveReport* next_report) const {
    for (const AssetRecord& record : visible_records) {
        for (const std::string& dep : record.deps) {
            if (key_to_record.find(dep) == key_to_record.end()) {
                next_report->diagnostics.push_back(make_error("missing-dependency",
                                                              "missing dependency: " + dep,
                                                              record.location, record.key));
            }
        }
    }

    std::unordered_set<std::string> visiting;
    std::unordered_set<std::string> visited;
    std::vector<std::string> stack;

    auto visit = [&](auto&& self, const AssetRecord& record) -> void {
        if (visited.find(record.key) != visited.end()) {
            return;
        }
        if (visiting.find(record.key) != visiting.end()) {
            next_report->diagnostics.push_back(
                make_error("dependency-cycle", "dependency cycle includes: " + record.key,
                           record.location, record.key));
            return;
        }

        visiting.insert(record.key);
        stack.push_back(record.key);
        for (const std::string& dep : record.deps) {
            const AssetRecord* dep_record = find_by_key(dep);
            if (dep_record != nullptr) {
                self(self, *dep_record);
            }
        }
        stack.pop_back();
        visiting.erase(record.key);
        visited.insert(record.key);
    };

    for (const AssetRecord& record : visible_records) {
        visit(visit, record);
    }
}

const AssetRecord* Registry::find_by_key(std::string_view key) const {
    auto found = key_to_record.find(std::string(key));
    if (found == key_to_record.end()) {
        return nullptr;
    }
    return &visible_records[found->second];
}

const AssetRecord* Registry::find_by_id(AssetId id) const {
    auto found = id_to_record.find(id);
    if (found == id_to_record.end()) {
        return nullptr;
    }
    return &visible_records[found->second];
}

std::vector<const AssetRecord*> Registry::find_by_type(std::string_view type) const {
    std::vector<const AssetRecord*> records;
    auto found = type_to_records.find(hash_text(type));
    if (found == type_to_records.end()) {
        return records;
    }
    records.reserve(found->second.size());
    for (const std::size_t index : found->second) {
        records.push_back(&visible_records[index]);
    }
    return records;
}

std::vector<const AssetRecord*> Registry::find_by_root(std::string_view root_name) const {
    std::vector<const AssetRecord*> records;
    auto found = root_to_records.find(hash_text(root_name));
    if (found == root_to_records.end()) {
        return records;
    }
    records.reserve(found->second.size());
    for (const std::size_t index : found->second) {
        records.push_back(&visible_records[index]);
    }
    return records;
}

const std::vector<AssetRoot>& Registry::roots() const {
    return root_list;
}

const std::vector<AssetRecord>& Registry::records() const {
    return visible_records;
}

const ResolveReport& Registry::report() const {
    return last_report;
}

std::size_t Registry::size() const {
    return visible_records.size();
}

bool Registry::empty() const {
    return visible_records.empty();
}

} // namespace gassets
