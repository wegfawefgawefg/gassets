# gassets

<p>
  <img src="assets/logo.svg" alt="gassets logo" width="96" height="96">
</p>

`gassets` is a small C++20 library for asset manifests and asset registry
resolution. It is intended for vendored game libraries and tools that need a
shared asset catalog without taking a dependency on an engine.

The library loads S-expression manifests through `gsexp`, stores asset records,
merges ordered content roots, resolves whole-record overrides, validates
dependencies, and provides lookup by key, id, type, and root.

`gassets` is not an asset manager. It does not decode files, own renderer
handles, install mods, run scripts, or define animation/audio/particle schemas.

## Target

- `gassets::gassets`: asset records, manifest load/save, registry resolution,
  dependency validation, lookup, and file info helpers.

## Add To A Project

The intended integration path is vendored source with CMake `add_subdirectory`.
Put `gsexp` and `gassets` somewhere under your project:

```text
third_party/
  gsexp/
  gassets/
```

Then wire them into CMake:

```cmake
set(GSEXP_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GSEXP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/gsexp)

set(GASSETS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GASSETS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/gassets)

target_link_libraries(my_game PRIVATE gassets::gassets)
```

For sibling development checkouts, `gassets` defaults
`GASSETS_GSEXP_SOURCE_DIR` to `../gsexp`. If your layout is different, set it
before adding `gassets`:

```cmake
set(GASSETS_GSEXP_SOURCE_DIR "${CMAKE_SOURCE_DIR}/third_party/gsexp" CACHE PATH "" FORCE)
add_subdirectory(third_party/gassets)
```

## Basic Use

```cpp
gassets::LoadManifestResult base =
    gassets::load_manifest_file("base/assets.lisp", "base", "base");
gassets::LoadManifestResult mod =
    gassets::load_manifest_file("mods/example/assets.lisp", "example", "mods/example");

gassets::Registry registry;
gassets::ResolveReport report = registry.rebuild({base.root, mod.root});

const gassets::AssetRecord* animation = registry.find_by_key("player.run");
std::vector<const gassets::AssetRecord*> textures = registry.find_by_type("texture");
```

## Manifest

```lisp
(assets
  (asset
    (key "player.run")
    (type "animation")
    (source "anims/player_run.lisp")
    (deps "texture.player")
    (tags "player" "movement"))
  (asset
    (key "texture.player")
    (type "texture")
    (source "graphics/player.png"))
  (asset
    (key "group.ui")
    (type "group")
    (virtual true)))
```

Fields are strict. Unknown fields are errors. `source` is required unless the
record explicitly uses `(virtual true)`.

## Build

```sh
./scripts/build.sh
```

## Run Demo

```sh
./scripts/run.sh
```

See [docs/spec.md](docs/spec.md) for the manifest and responsibility boundary.
