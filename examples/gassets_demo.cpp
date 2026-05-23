#include "gassets/gassets.hpp"

#include <iostream>

namespace {

void print_diagnostics(const std::vector<gassets::Diagnostic>& diagnostics) {
    for (const gassets::Diagnostic& diagnostic : diagnostics) {
        std::cout << gassets::severity_name(diagnostic.severity) << ": " << diagnostic.code << ": "
                  << diagnostic.message;
        if (!diagnostic.related_key.empty()) {
            std::cout << " [" << diagnostic.related_key << "]";
        }
        std::cout << "\n";
    }
}

} // namespace

int main() {
    const char* base_manifest = R"(
(assets
  (asset (key "title.logo") (type "texture") (source "graphics/title_logo.png")
         (tags "ui" "title"))
  (asset (key "player.run") (type "animation") (source "anims/player_run.lisp")
         (deps "texture.player"))
  (asset (key "texture.player") (type "texture") (source "graphics/player.png")))
)";

    const char* mod_manifest = R"(
(assets
  (asset (key "player.run") (type "animation") (source "mods/fast_player_run.lisp")
         (deps "texture.player"))
  (asset (key "mod.bundle") (type "group") (virtual true) (tags "demo")))
)";

    gassets::LoadManifestResult base =
        gassets::load_manifest_string(base_manifest, "base/assets.lisp", "base", "base");
    gassets::LoadManifestResult mod =
        gassets::load_manifest_string(mod_manifest, "mod/assets.lisp", "mod", "mod");

    print_diagnostics(base.diagnostics);
    print_diagnostics(mod.diagnostics);
    if (!base.ok() || !mod.ok()) {
        return 1;
    }

    gassets::Registry registry;
    gassets::ResolveReport report = registry.rebuild({base.root, mod.root});
    print_diagnostics(report.diagnostics);

    std::cout << "visible assets: " << registry.size() << "\n";
    for (const gassets::AssetRecord& record : registry.records()) {
        std::cout << "  " << record.key << " type=" << record.type;
        if (record.virtual_asset) {
            std::cout << " virtual";
        } else {
            std::cout << " source=" << record.source;
        }
        std::cout << "\n";
    }

    const gassets::AssetRecord* run = registry.find_by_key("player.run");
    if (run != nullptr) {
        std::cout << "player.run resolved to " << run->source << "\n";
    }

    return report.ok() ? 0 : 1;
}
