#include "gassets/manifest.hpp"

#include "gassets/file_info.hpp"
#include "gassets/hash.hpp"
#include "gsexp/sexp.hpp"

#include <sstream>
#include <unordered_set>

namespace gassets {
namespace {

Diagnostic make_error(std::string code, std::string message, std::string source_name,
                      std::string key = {}) {
    Diagnostic diagnostic;
    diagnostic.severity = DiagnosticSeverity::Error;
    diagnostic.code = std::move(code);
    diagnostic.message = std::move(message);
    diagnostic.location.source_name = std::move(source_name);
    diagnostic.related_key = std::move(key);
    return diagnostic;
}

Diagnostic make_warning(std::string code, std::string message, std::string source_name,
                        std::string key = {}) {
    Diagnostic diagnostic =
        make_error(std::move(code), std::move(message), std::move(source_name), std::move(key));
    diagnostic.severity = DiagnosticSeverity::Warning;
    return diagnostic;
}

bool is_head(gsexp::Node node, std::string_view name) {
    return node.is_list() && node.head().is_atom(name);
}

std::string string_arg(gsexp::FormView form, std::string_view field) {
    std::optional<std::string> value = form.get_string(field);
    return value ? *value : std::string();
}

bool bool_arg(gsexp::FormView form, std::string_view field, bool fallback) {
    gsexp::Node value = form.find_arg(field, 0);
    if (!value.valid()) {
        return fallback;
    }
    if (value.is_atom("true")) {
        return true;
    }
    if (value.is_atom("false")) {
        return false;
    }
    return fallback;
}

std::vector<std::string> string_list(gsexp::FormView form, std::string_view field) {
    std::vector<std::string> values;
    gsexp::Node list = form.find(field);
    if (!list.valid()) {
        return values;
    }

    bool first = true;
    for (gsexp::Node child : list.children()) {
        if (first) {
            first = false;
            continue;
        }
        if (child.is_string() || child.type() == gsexp::ValueType::Atom) {
            values.emplace_back(child.text());
        }
    }
    return values;
}

bool known_asset_field(std::string_view field) {
    return field == "key" || field == "type" || field == "source" || field == "metadata" ||
           field == "deps" || field == "tags" || field == "virtual";
}

void validate_unknown_fields(gsexp::FormView form, std::string_view form_name,
                             std::string_view source_name, std::vector<Diagnostic>* diagnostics) {
    bool first = true;
    for (gsexp::Node child : form.node().children()) {
        if (first) {
            first = false;
            continue;
        }
        if (!child.is_list() || !child.head().valid()) {
            diagnostics->push_back(
                make_error("invalid-form", "expected field form inside " + std::string(form_name),
                           std::string(source_name)));
            continue;
        }
        const std::string_view field = child.head().text();
        if (form_name == "asset" && !known_asset_field(field)) {
            diagnostics->push_back(make_error("unknown-field",
                                              "unknown asset field: " + std::string(field),
                                              std::string(source_name)));
        }
    }
}

AssetRecord parse_asset(gsexp::Node node, const AssetRoot& root,
                        std::vector<Diagnostic>* diagnostics) {
    gsexp::FormView form(node);
    AssetRecord record;
    record.root_id = root.id;
    record.location.source_name = root.manifest_source;

    validate_unknown_fields(form, "asset", root.manifest_source, diagnostics);

    record.key = string_arg(form, "key");
    record.type = string_arg(form, "type");
    record.source = string_arg(form, "source");
    record.metadata = string_arg(form, "metadata");
    record.deps = string_list(form, "deps");
    record.tags = string_list(form, "tags");
    record.virtual_asset = bool_arg(form, "virtual", false);

    if (record.key.empty()) {
        diagnostics->push_back(
            make_error("missing-key", "asset is missing key", root.manifest_source));
    }
    if (record.type.empty()) {
        diagnostics->push_back(
            make_error("missing-type", "asset is missing type", root.manifest_source, record.key));
    }
    if (record.source.empty() && !record.virtual_asset) {
        diagnostics->push_back(make_error("missing-source",
                                          "asset needs source or explicit (virtual true)",
                                          root.manifest_source, record.key));
    }
    if (!record.source.empty() && record.virtual_asset) {
        diagnostics->push_back(make_warning("virtual-source",
                                            "virtual asset has a source; source will be preserved",
                                            root.manifest_source, record.key));
    }

    record.id = hash_text(record.key);
    record.type_id = hash_text(record.type);
    return record;
}

void validate_duplicate_keys(const AssetRoot& root, std::vector<Diagnostic>* diagnostics) {
    std::unordered_set<std::string> keys;
    for (const AssetRecord& record : root.records) {
        if (record.key.empty()) {
            continue;
        }
        if (!keys.insert(record.key).second) {
            diagnostics->push_back(make_error("duplicate-key",
                                              "duplicate asset key inside root: " + record.key,
                                              root.manifest_source, record.key));
        }
    }
}

std::string string_form(std::string_view name, std::string_view value) {
    std::ostringstream output;
    output << "    (" << name << " " << gsexp::quote_string(value) << ")\n";
    return output.str();
}

std::string list_form(std::string_view name, const std::vector<std::string>& values) {
    if (values.empty()) {
        return {};
    }

    std::ostringstream output;
    output << "    (" << name;
    for (const std::string& value : values) {
        output << " " << gsexp::quote_string(value);
    }
    output << ")\n";
    return output.str();
}

} // namespace

bool LoadManifestResult::ok() const {
    for (const Diagnostic& diagnostic : diagnostics) {
        if (diagnostic.severity == DiagnosticSeverity::Error) {
            return false;
        }
    }
    return true;
}

LoadManifestResult load_manifest_string(std::string_view text, std::string source_name,
                                        std::string root_name, std::string root_path) {
    LoadManifestResult loaded;
    loaded.root.name = std::move(root_name);
    loaded.root.path = std::move(root_path);
    loaded.root.manifest_source = std::move(source_name);
    loaded.root.id = hash_text(loaded.root.name);

    gsexp::ParseResult parsed = gsexp::parse(text);
    if (!parsed.ok) {
        for (const gsexp::Diagnostic& source_diagnostic : parsed.diagnostics) {
            Diagnostic diagnostic;
            diagnostic.severity = DiagnosticSeverity::Error;
            diagnostic.code = "parse-error";
            diagnostic.message = source_diagnostic.message;
            diagnostic.location.source_name = loaded.root.manifest_source;
            diagnostic.location.line = source_diagnostic.line;
            diagnostic.location.column = source_diagnostic.column;
            loaded.diagnostics.push_back(std::move(diagnostic));
        }
        return loaded;
    }

    if (parsed.root_count() != 1 || !parsed.root(0).is_list() ||
        !parsed.root(0).head().is_atom("assets")) {
        loaded.diagnostics.push_back(make_error(
            "invalid-root", "manifest root must be (assets ...)", loaded.root.manifest_source));
        return loaded;
    }

    gsexp::Node root = parsed.root(0);
    bool first = true;
    for (gsexp::Node child : root.children()) {
        if (first) {
            first = false;
            continue;
        }
        if (!is_head(child, "asset")) {
            loaded.diagnostics.push_back(make_error("unknown-form",
                                                    "assets manifest only accepts asset forms",
                                                    loaded.root.manifest_source));
            continue;
        }
        loaded.root.records.push_back(parse_asset(child, loaded.root, &loaded.diagnostics));
    }

    validate_duplicate_keys(loaded.root, &loaded.diagnostics);
    return loaded;
}

LoadManifestResult load_manifest_file(const std::filesystem::path& path, std::string root_name,
                                      std::string root_path) {
    std::error_code error;
    std::optional<std::string> text = read_text_file(path, &error);
    if (!text) {
        LoadManifestResult result;
        result.root.name = std::move(root_name);
        result.root.path = std::move(root_path);
        result.root.manifest_source = path.string();
        result.root.id = hash_text(result.root.name);
        result.diagnostics.push_back(make_error(
            "read-failed", "could not read manifest: " + error.message(), path.string()));
        return result;
    }

    return load_manifest_string(*text, path.string(), std::move(root_name), std::move(root_path));
}

std::string save_manifest_string(const AssetRoot& root) {
    std::ostringstream output;
    output << "(assets\n";
    for (const AssetRecord& record : root.records) {
        output << "  (asset\n";
        output << string_form("key", record.key);
        output << string_form("type", record.type);
        if (!record.source.empty()) {
            output << string_form("source", record.source);
        }
        if (!record.metadata.empty()) {
            output << string_form("metadata", record.metadata);
        }
        if (record.virtual_asset) {
            output << "    (virtual true)\n";
        }
        output << list_form("deps", record.deps);
        output << list_form("tags", record.tags);
        output << "  )\n";
    }
    output << ")\n";
    return output.str();
}

bool save_manifest_file(const std::filesystem::path& path, const AssetRoot& root,
                        std::error_code* error) {
    return write_text_file(path, save_manifest_string(root), error);
}

} // namespace gassets
