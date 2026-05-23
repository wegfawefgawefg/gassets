#include "gassets/gassets.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void check(bool condition, const char* message) {
    if (condition) {
        return;
    }
    std::cerr << "FAIL: " << message << "\n";
    ++failures;
}

bool has_error(const std::vector<gassets::Diagnostic>& diagnostics, std::string_view code) {
    for (const gassets::Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.severity == gassets::DiagnosticSeverity::Error && diagnostic.code == code) {
            return true;
        }
    }
    return false;
}

gassets::AssetRoot root_from_text(const char* text, const char* name) {
    gassets::LoadManifestResult loaded =
        gassets::load_manifest_string(text, std::string(name) + ".assets", name, name);
    check(loaded.ok(), "manifest should load");
    return loaded.root;
}

void test_manifest_load() {
    const char* text = R"(
(assets
  (asset
    (key "player.run")
    (type "animation")
    (source "anims/player_run.lisp")
    (metadata "anims/player_run.meta.lisp")
    (deps "texture.player")
    (tags "player" "movement"))
  (asset
    (key "texture.player")
    (type "texture")
    (source "graphics/player.png")))
)";

    gassets::LoadManifestResult loaded =
        gassets::load_manifest_string(text, "base/assets.lisp", "base", "base");

    check(loaded.ok(), "valid manifest should load");
    check(loaded.root.records.size() == 2, "manifest should contain two assets");
    check(loaded.root.records[0].key == "player.run", "key should parse");
    check(loaded.root.records[0].type == "animation", "type should parse");
    check(loaded.root.records[0].source == "anims/player_run.lisp", "source should parse");
    check(loaded.root.records[0].metadata == "anims/player_run.meta.lisp", "metadata should parse");
    check(loaded.root.records[0].deps.size() == 1, "deps should parse");
    check(loaded.root.records[0].tags.size() == 2, "tags should parse");
}

void test_virtual_asset() {
    const char* text = R"(
(assets
  (asset
    (key "group.ui")
    (type "group")
    (virtual true)
    (tags "ui")))
)";

    gassets::LoadManifestResult loaded =
        gassets::load_manifest_string(text, "virtual.assets", "base", "base");
    check(loaded.ok(), "explicit virtual asset should load");
    check(loaded.root.records.size() == 1, "virtual manifest should contain one asset");
    check(loaded.root.records[0].virtual_asset, "virtual flag should parse");
}

void test_manifest_errors() {
    const char* text = R"(
(assets
  (asset
    (key "bad.asset")
    (type "texture")
    (unknown "x")))
)";

    gassets::LoadManifestResult loaded =
        gassets::load_manifest_string(text, "bad.assets", "base", "base");
    check(!loaded.ok(), "invalid manifest should fail");
    check(has_error(loaded.diagnostics, "unknown-field"), "unknown fields should be errors");
    check(has_error(loaded.diagnostics, "missing-source"), "missing source should be an error");
}

void test_registry_override_and_lookup() {
    gassets::AssetRoot base = root_from_text(R"(
(assets
  (asset (key "player.run") (type "animation") (source "base/player_run.lisp")
         (deps "texture.player"))
  (asset (key "texture.player") (type "texture") (source "base/player.png")))
)",
                                             "base");

    gassets::AssetRoot mod = root_from_text(R"(
(assets
  (asset (key "player.run") (type "animation") (source "mods/player_run.lisp")
         (deps "texture.player")))
)",
                                            "mod");

    gassets::Registry registry;
    gassets::ResolveReport report = registry.rebuild({base, mod});

    check(report.ok(), "override registry should resolve");
    check(registry.size() == 2, "override should keep one visible record per key");
    check(report.overrides.size() == 1, "override should be reported");

    const gassets::AssetRecord* run = registry.find_by_key("player.run");
    check(run != nullptr, "lookup by key should find overridden asset");
    check(run != nullptr && run->source == "mods/player_run.lisp", "later root should win");
    check(registry.find_by_id(gassets::hash_text("player.run")) == run, "lookup by id should work");
    check(registry.find_by_type("animation").size() == 1, "lookup by type should work");
    check(registry.find_by_root("mod").size() == 1, "lookup by root should work");
}

void test_dependency_errors() {
    gassets::AssetRoot root = root_from_text(R"(
(assets
  (asset (key "a") (type "data") (source "a.lisp") (deps "missing")))
)",
                                             "base");

    gassets::Registry registry;
    gassets::ResolveReport report = registry.rebuild({root});
    check(!report.ok(), "missing dependency should fail");
    check(has_error(report.diagnostics, "missing-dependency"),
          "missing dependency should be reported");
}

void test_dependency_cycle() {
    gassets::AssetRoot root = root_from_text(R"(
(assets
  (asset (key "a") (type "data") (source "a.lisp") (deps "b"))
  (asset (key "b") (type "data") (source "b.lisp") (deps "a")))
)",
                                             "base");

    gassets::Registry registry;
    gassets::ResolveReport report = registry.rebuild({root});
    check(!report.ok(), "dependency cycle should fail");
    check(has_error(report.diagnostics, "dependency-cycle"), "cycle should be reported");
}

void test_save_round_trip() {
    gassets::AssetRoot root = root_from_text(R"(
(assets
  (asset (key "texture.player") (type "texture") (source "graphics/player.png")
         (tags "player")))
)",
                                             "base");

    std::string saved = gassets::save_manifest_string(root);
    gassets::LoadManifestResult loaded =
        gassets::load_manifest_string(saved, "saved.assets", "base", "base");
    check(loaded.ok(), "saved manifest should reload");
    check(loaded.root.records.size() == 1, "saved manifest should preserve assets");
    check(loaded.root.records[0].tags.size() == 1, "saved manifest should preserve tags");
}

void test_file_info() {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "gassets_test.txt";
    std::error_code error;
    check(gassets::write_text_file(path, "asset data", &error), "write_text_file should work");
    std::optional<gassets::FileInfo> info = gassets::read_file_info(path, &error);
    check(info.has_value(), "read_file_info should work");
    check(info.has_value() && info->size == 10, "file size should be reported");
    std::filesystem::remove(path, error);
}

} // namespace

int main() {
    test_manifest_load();
    test_virtual_asset();
    test_manifest_errors();
    test_registry_override_and_lookup();
    test_dependency_errors();
    test_dependency_cycle();
    test_save_round_trip();
    test_file_info();

    if (failures != 0) {
        std::cerr << failures << " test failure(s)\n";
        return EXIT_FAILURE;
    }

    std::cout << "gassets tests passed\n";
    return EXIT_SUCCESS;
}
