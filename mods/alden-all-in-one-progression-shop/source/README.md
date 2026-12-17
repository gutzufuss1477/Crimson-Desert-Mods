## Alden Shop 18 · Steam build 27471360

[Build both editions from local inputs](search-18/README.md). The 17.x preparation script below provides the previous catalog and shop layouts.

## Build 27311695

DLC 17.4.18 and No DLC 17.3.15 use native/prepare_b27311695.py and tooling/build_data_b27279318.py. [Build instructions](../../../tooling/README.md).

## Build 27279318

DLC 17.4.17 and No DLC 17.3.14 use native/prepare_b27279318.py and tooling/build_data_b27279318.py. [Build instructions](../../../tooling/README.md).

## Build 27031466

DLC 17.4.15 and No DLC 17.3.12 use native/prepare_b27031466.py and build_data_b27031466.py. [Build instructions](../../../tooling/README.md).

## Build 26949954

DLC 17.4.14 and No DLC 17.3.11 use native/prepare_b26949954.py and build_data_b26949954.py. [Build instructions](../../../tooling/README.md).

## Build 26776744

Use native/prepare_b26776744.py and build_data_b26776744.py for DLC 17.4.12 and No DLC 17.3.9. See the [build instructions](../../../tooling/README.md).

## Previous release: build 26636972

Use `native/prepare_b26636972.py` and `build_data_b26636972.py` for DLC 17.4.6 / No DLC 17.3.7. See [current build instructions](../../../tooling/README.md). The older recipes below are retained for provenance. Full game-derived inputs and generated headers stay local.

# Alden release source — 17.4.3 DLC / 17.3.4 No DLC

`build_checked_shop.py` builds the current two variants for Steam 26480954. It consumes the exact published 17.4.2 DLC or 17.3.3 regular ZIP and corresponding generated native build directory, current extracted base data, matching executable, DMM parser, Python lz4 and MSVC tools. The existing native profile and hook addresses remain unchanged. The complete inputs include game-derived files and are not distributed in Git.

```powershell
python build_checked_shop.py --variant dlc --previous-build C:\Inputs\alden-dlc-17.4.2-b26480954 --current-data C:\Inputs\current\raw\base --parser-dir C:\Inputs\parser --game-exe C:\Inputs\CrimsonDesert.exe --output C:\Output\AldenDLC17.4.3
python test_checked_shop.py --variant dlc --parser-dir C:\Inputs\parser --data C:\Inputs\current --package C:\Output\AldenDLC17.4.3\Alden_Shop_DLC.zip --previous-package C:\Inputs\alden-dlc-17.4.2-b26480954\Alden_Shop_DLC.zip --equip-all C:\Inputs\EquipAllArmor.json --steelheart C:\Inputs\Steelheart.json --better-inventory C:\Inputs\BetterInventory3.3.zip --report C:\Output\AldenDLC17.4.3\CURRENT_DATA_CHECKS.json
```

For No DLC, select `regular`, supply 17.3.3 inputs and use output version 17.3.4 / `Alden_Shop_No_DLC.zip`. The current-data check uses `raw/base`, `raw/dlc` and an archive `inventory.json`; see the [recipe](../../../recipes/alden-current-dlc-b26480954/) for provenance and scope.

Both builders append Long Horn and Water after all existing offers, preserving stock/save identities. Materials increases to 41. The DLC build assigns the existing DLC rows to tab 9 (tenth tab), appends its localization label and regenerates the reversible UI insertion while retaining the native grid and dependencies. No DLC item table or texture is bundled. `CHECKED_*_README.txt` are pinned package texts. Published on 7 November 2026: DLC as main file, No DLC as optional. The author confirmed the DLC build in game; its ASI and game payloads are unchanged after readme finalization. No DLC has not had a separate gameplay test.

# Published hotfix source — 17.3.3 / 17.4.2

The current release entry point is `build_release_hotfix.py`, with the [26480954 native profile](../../../recipes/alden-hotfix-b26480954/native-profile.json). It consumes the verified previous package and its local generated native build, current official base tables, matching EXE, DMM parser and original Better Inventory 3.3 archive. Select `--variant regular` or `--variant dlc`.

```powershell
python build_release_hotfix.py --variant regular --previous-build C:\Inputs\alden-release-17.3.2-b26448710 --current-data C:\Inputs\b26480954 --parser-dir C:\Inputs\parser --game-exe C:\Inputs\CrimsonDesert.exe --better-inventory C:\Inputs\BetterInventory3.3.zip --output C:\Output\Alden17.3.3
```

For DLC, pass `--variant dlc` and the previous 17.4.1 build directory. The historical `build_dlc_shop.py` and its [catalog recipe](../../../recipes/alden-dlc-b26361232/) document construction of that input. Historical full builders pin their matching readmes instead of using current release text.

The hotfix preserves the previous native/filter/catalog sources and all UI edits byte-for-byte, remaps the verified native addresses, rebuilds native regression fixtures and refreshes official localization. It keeps the complete Alden StoreInfo record unchanged and takes all other merchants from current official data. Price targets are unchanged. No Alfred source, additional native API or merchant redistribution is used.

The [release recipe](../../../recipes/alden-hotfix-b26480954/) records input hashes, native/data/composition checks, Defender scans and download-verified Nexus publication. Native fixtures do not constitute a full game test. These builds await gameplay confirmation; DLC runtime remains unverified. Complete generated game-derived headers, native build outputs and game assets remain outside Git.

---

# Historical 17.3.2 full-builder notes

The historical full builder targets **Steam build 26448710**, using the [native profile](../../../recipes/alden-v17.3.2-b26448710/native-profile.json) and [original data hashes](../../../recipes/b26448710/input-hashes.json). This is the regular shop update; DLC preview changes are excluded. Native/data validation passes. The author confirmed the candidate in game on 5 November 2026; the published ASI and all game payloads are identical, with a readme-only finalization.

v17.3 adds an Original tab containing Alden's 40 native offers. The existing 567 mod offers retain their stock identities and 1 Copper prices. Original limits and unlock/restock conditions are retained; 31 original items keep their normal prices and nine shared items retain the existing 1 Copper price. The new offers have separate stock/save indices 567–606. Historical vanilla purchase counters are not migrated. There are 607 offers, 598 distinct items and nine tabs; conditional or sold-out offers may be hidden. Tab counters show catalog sizes.

The [field converter](../../../tooling/crimson_mod_tools/field_patches_204.py) exposes `alden_prices` and `steelheart_stamina`. Supply the official DMM parser, the vanilla ItemInfo body, legacy manifests and the catalog item IDs. Conversion requires an exact parser round-trip and byte-identical effects to the original patches. No parser binary or third-party assets are redistributed. The parser binding used for game 2.04.05 comes from [dmm-parser commit cb1296e](https://github.com/exodiaprivate-eng/dmm-parser/commit/cb1296e8261818e0f6661a21de258ae2cdc8a161); later schemas may target a different game build.

Run the composition regression from the repository root with local, legally obtained inputs:

```powershell
python tooling/test_field_patches_204.py --parser-python C:\Inputs\parser --body C:\Inputs\iteminfo.staticinfobody --alden-prices C:\Inputs\Alden17.2-Preise.json --catalog recipes/alden-v17-b26361232/categories.json --steelheart C:\Inputs\Steelheart9.json --equip-all C:\Inputs\EquipAllArmor.json
```

The regression checks exact original effects, both application orders, repeat application, preserved armor edits and rejection of changed original data. The [v17.2.1 recipe](../../../recipes/alden-v17.2.1-b26361232/) contains the exact release manifest, hashes and current confirmation scope. Combined gameplay was confirmed on 4 November 2026; DLC data remain unverified.

## v17.2 category runtime

The ASI inserts nine category controls into the supported buy UI in memory. The package contains 19 Alden data/language files and its own `aldencategorytabs.css`. None of its 20 game paths overlaps the 36 original Better Inventory 3.3 paths. Both DMM load orders therefore produce identical effective files. No Better Inventory assets are bundled.

The native 2×4 buy grid remains without Better Inventory; the original Better Inventory 3×5 grid remains when installed separately. Replace old Alden files and its matching ASI completely when updating. See the [installation instructions](../).

## Build

Use Python with Capstone, lz4, the official DMM parser binding and Visual Studio x64 C++ build tools, including the Windows SDK resource compiler:

```powershell
python build_runtime_shop.py --alden C:\Inputs\Alden17.1.zip --better-inventory C:\Inputs\BetterInventory3.3.zip --vanilla-ui C:\Inputs\npcstorebuyview2_game.uibinary --vanilla-data C:\Inputs\b26448710 --parser-dir C:\Inputs\parser --exe C:\Inputs\CrimsonDesert.exe --output C:\Output\AldenRuntime
```

The game executable, UI/archive inputs and original StoreInfo body/header are checked against exact hashes for Steam build 26448710. Better Inventory is a build-time verification input, not a runtime dependency. The build first verifies the known eight-tab trees, adds only the ninth header and All counter, then checks reversibility and the unchanged buy-grid subtree. `original_shop.py` appends the original offers, independently parses both tables with DMM, preserves all other current merchants, and verifies that only the nine shared original items occur in the price recipe. Existing localization records and offsets are retained while one new label is appended in all 15 languages. Generated game-derived headers, fixtures and complete game assets belong in the local output directory, outside Git.

`runtime_build_inputs.py` provides read-only archive and dependency-list helpers. `ui_binary.py` decodes the build-specific tree for validation. `native/build_runtime.cmd` runs in the generated output directory and compiles the helper and regression hosts. The build reuses licensed [MinHook 1.3.4 source](../../mining-helmet-always-on/source/src/vendor/minhook/) and includes its license. `native/build.cmd` remains the legacy v17.1 build entry.

The working-tree runtime build now uses `/MD` consistently for the helper, MinHook and regression hosts, with Control Flow Guard on every object and ASLR/DEP retained. It uses the official shared Microsoft runtime instead of embedding a separate static copy. Install the current [Microsoft Visual C++ v14 Redistributable, x64](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) when needed. Runtime DLLs are not bundled. `version.rc` reads the generated `version_generated.h` for honest product/version metadata; this is not an Authenticode signature.

The current builder produces **17.3.2** for both package and helper. It reuses the validated 17.2.1 field-level price targets and the regular 17.3 stock identities. StoreInfo is rebuilt from current originals; no ItemInfo replacement or shared UI file is introduced. The author confirmed the 17.3 Original tab, native stocks and price exceptions on the older build. The author also confirmed the new helper and rebased table on build 26448710 on 5 November 2026.

## Runtime behavior

The UI decoder hook at the profile's `Deserialize` RVA recognizes exact vanilla or original Better Inventory 3.3 buy trees. Four reversible edits insert Alden's tab subtree and root selector/counts. The original grid, other UI bytes and all 46 stylesheet dependencies remain unchanged. A per-call borrowed memory reader supplies the augmented bytes to the original decoder once; the loader retains ownership of the source buffer. The original cursor advances only after successful complete decoding. Unsupported UI passes through unchanged.

When the native `LoadCss` function loads `NpcStore2.css`, the helper compiles its authored CSS through `CompileCss` and registers/binds it through `DecodeCss`, using the selected native profile. Cached CSS uses the native reuse path. The compiler receives a private mutable copy, and compiled output is released through the game's destructor. This follows the observed load order: UI preloading can precede stylesheet initialization.

Category callbacks activate only after successful style registration. Optional style failure preserves native view construction, hides the category bar and retains the complete unfiltered shop. Executable hash, function bytes, memory-reader vtable and mounted category CSS are guarded. Legacy Alden buy-UI replacements are refused, exposing an incomplete upgrade. Hook activation rolls back on failure. Existing category filtering, purchase identity, localized labels and single-step input remain in use.

## Validation

The previous runtime and shared-runtime rebuild were confirmed in game on a non-DLC installation on 3–4 November 2026. The author separately confirmed the Original tab, native stocks and expected prices on 4 November 2026. Save/reload stock persistence was not separately reported.

Native regressions cover category callbacks, purchase/stock identity, reopen, merchant isolation, thread ownership, reentrancy, unsupported/truncated input, EOF/decode failures and nested/concurrent loads. The isolated host executes the original 64-byte memory-read routine, actual dependency-consumer branch flow and real MinHook redirects/trampolines/cleanup. The dependency consumer reproduces the old missing-CSS abort and verifies normal UI binding with late CSS registration, including optional style failure. CSS compiler/decoder and renderer calls are fixtures, not a complete game execution.

Static checks preserve all 706 price effects and the existing 567 stock rows, restore exact input trees when UI edits are reversed and show no shared paths with original Better Inventory. New native regressions cover all nine overlapping items, separate original/mod purchase pointers, sparse conditional stock and rejection of unfamiliar stock indices. The native mounted-file guard accepts standalone/Better Inventory fixtures and rejects missing CSS or obsolete Alden UI. The helper refuses loading into an unrelated process.

Alden alone and reversed load order lack separate gameplay confirmation. No DLC installation/tester was available; DLC data tables are unvalidated. Optional-texture fixture checks do not prove DLC compatibility. No DLC-exclusive content is added. See the [release recipe](../../../recipes/alden-v17.2-b26361232/).

## Catalog, localization and input provenance

The [v17 catalog](../../../recipes/alden-v17-b26361232/) remains unchanged within its existing tabs: 567 items, eight original categories and deliberate Tier I limits for tiered Abyss Gear. The ninth Original tab is derived from the guarded vanilla StoreInfo table. `translations.json` holds all 15 language variants; `aldencategorytabs.css` defines label sizing/wrapping. The previous eight-tab English labels/wrapping were confirmed in game; the ninth tab was confirmed present and functional in game.

The v17.1 `fix_tab_input.py` / `test_tab_input.py` artifacts document the retained input fix. Both tab keyguides use the native `need-trigger-downonce-release=True` setting, preventing press and release from advancing twice. No artificial cooldown or input polling is added. Historical versions remain in Git history and their release recipes. Earlier local compatibility experiment builders are not release entry points or dependencies.
