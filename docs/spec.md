# gassets Specification

`gassets` is an asset-agnostic registry. It knows what assets exist, what type
they claim to be, which content root owns them, and which record wins after
ordered roots are merged.

It does not load textures, animations, particles, audio, or gameplay data.

## Responsibilities

1. Define stable asset ids, type ids, and root ids.
2. Load and save S-expression asset manifests.
3. Store asset key, type, source path, metadata path, dependencies, tags, owner
   root, and virtual flag.
4. Merge ordered roots with deterministic whole-record replacement.
5. Report duplicate keys inside one root.
6. Report missing dependencies and dependency cycles after merge.
7. Provide lookup by key, id, type, and root.
8. Provide file info helpers for timestamp/hash checks.

## Not Responsible

1. No mod enable/disable policy.
2. No remote catalog or install logic.
3. No decoding or renderer handles.
4. No schema for animation, particle, audio, tile, entity, or gameplay files.
5. No global singleton.
6. No Lua or scripting.
7. No legacy Gubsy/TOML/JSON/YAML compatibility.

## Manifest Shape

```lisp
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
    (source "graphics/player.png"))
  (asset
    (key "group.ui")
    (type "group")
    (virtual true)
    (tags "ui")))
```

## Field Rules

1. `key` is required.
2. `type` is required.
3. `source` is required unless `(virtual true)` is present.
4. `metadata` is optional and points to a typed sidecar file.
5. `deps` is optional and contains asset keys.
6. `tags` is optional passive metadata for tools and callers.
7. Unknown fields are errors.

## Override Rules

1. Roots are merged in caller-provided order.
2. If a later root defines the same key, it replaces the entire earlier record.
3. Replacement is whole-record replacement, not field patching.
4. Diagnostics report overrides as warnings and also record structured override
   entries in `ResolveReport`.
5. Typed libraries may define their own patching inside their own metadata
   files. `gassets` does not patch generic asset records.

## Id Rules

1. Asset ids are stable hashes of asset keys.
2. Type ids are stable hashes of type strings.
3. Root ids are stable hashes of root names.
4. Manifests keep strings. Runtime lookup can use ids.

## Integration

`gmods` should feed ordered roots into `gassets`. A non-modded game can pass one
base root directly. Typed libraries such as `ganim`, `gparticles`, and `gaudio`
query assets by type and then load their own files.
