#pragma once

#include "gassets/types.hpp"

#include <cstddef>
#include <string_view>
#include <unordered_map>

namespace gassets {

class Registry {
  public:
    ResolveReport rebuild(std::vector<AssetRoot> roots);

    const AssetRecord* find_by_key(std::string_view key) const;
    const AssetRecord* find_by_id(AssetId id) const;
    std::vector<const AssetRecord*> find_by_type(std::string_view type) const;
    std::vector<const AssetRecord*> find_by_root(std::string_view root_name) const;

    const std::vector<AssetRoot>& roots() const;
    const std::vector<AssetRecord>& records() const;
    const ResolveReport& report() const;
    std::size_t size() const;
    bool empty() const;

  private:
    void index_record(const AssetRecord& record, std::size_t record_index);
    void validate_dependencies(ResolveReport* next_report) const;

    std::vector<AssetRoot> root_list;
    std::vector<AssetRecord> visible_records;
    std::unordered_map<std::string, std::size_t> key_to_record;
    std::unordered_map<AssetId, std::size_t> id_to_record;
    std::unordered_map<AssetTypeId, std::vector<std::size_t>> type_to_records;
    std::unordered_map<RootId, std::vector<std::size_t>> root_to_records;
    ResolveReport last_report;
};

} // namespace gassets
