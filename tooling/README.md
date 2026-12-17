## Steam build 27471360

- **Alden Shop 18.1.4 and 18.0.4** — Follow the [Alden build guide](../mods/alden-all-in-one-progression-shop/source/search-18/README.md). The builder preserves the current game text in all 15 languages. Both ZIPs were reproduced byte for byte from local inputs.
- **Bank Refresh 1.4.4** — Run `build.cmd` from `mods/faster-bank-refresh-gold-and-bonds/source/src` with x64 MSVC and the Windows SDK. It runs scheduling, hook and loader tests. The release ZIP contains the production Bank_Refresh.asi, the existing Bank_Refresh.ini, both licenses and installation notes.

The other seven packages use the earlier builds below. Historical versions are available from their Git tags.

## Steam build 27311695

Use an x64 MSVC toolchain. The following paths are relative to the repository root.

- **Mount displays and Bank** — Use the existing build 27279318 instructions and inputs below. There are no changes to these three binaries.
- **Steelheart** — Run `build.cmd` in the mount mod's `variants/steelheart-horseshoes/src` directory. It uses the shared MinHook sources from Mining Helmet. From that directory run `python make_test_fixture.py EXTRACTED_GROUPS equip-buffs.bin`, then `out/tests.exe PATH_TO_GAME_EXE equip-buffs.bin` to check the base-game and DLC horseshoe records.
- **Mining Helmet** — Run source/src/build.cmd in the Mining Helmet mod directory.
- **Healthbar** — Run source/native/build.cmd from the Healthbar mod. For each variant, run tooling/build_data_b27279318.py with --recipe pointing to its JSON in source/profiles/b27311695, --current pointing to clean extracted build 27311695 groups, --previous-game to the extracted 26949954 groups, --previous to the corresponding Healthbar 6.2 ZIP, --asi to Healthbar Visibility.asi and --output to the new ZIP. The recipe filenames identify the previous Nexus file IDs. Git must be available to merge the HUD markup.
- **Alden 18** — Follow the [search and catalog build instructions](../mods/alden-all-in-one-progression-shop/source/search-18/README.md) for both editions.
- **Previous Alden 17 builds** — Run source/native/prepare_b27311695.py with --variant regular or dlc, --ui pointing to the clean npcstorebuyview2_game.uibinary, --previous-fixtures pointing to the matching build 26776744 native fixtures, --minhook to the vendored MinHook source and --output to a build directory. Run build_runtime.cmd there. Then run tooling/build_data_b27279318.py with --recipe pointing to regular.json or dlc.json in source/profiles/b27311695, --current to clean extracted build 27311695 groups, --previous to archive 24946 or 24947 respectively, --asi to Alden Category Tabs.asi, --parser to a compatible dmm_parser.pyd and --output to the new ZIP. Install Python lz4 and use the Python version supported by the parser.

The five data/UI ZIPs were reproduced byte-for-byte with the release binaries. The shared native resolver and the four current profiles are under tooling/native. The Alden preparation script copies its profile and resolver into the output directory. Mining Helmet embeds linker timestamps, so a local rebuild can have a different SHA-256.

## Crimson Desert 2.07.00 · Steam 27279318

Use an x64 MSVC toolchain. The following paths are relative to the repository root.

- **Mount displays** — Run python tooling/prepare_mount_fixture_b27279318.py --exe PATH_TO_GAME_EXE, then tooling/build_allstats_204.cmd and tooling/build_speed_204.cmd.
- **Steelheart** — Run `build.cmd` in the mount mod's `variants/steelheart-horseshoes/src` directory. It uses the shared MinHook sources from Mining Helmet. From that directory run `python make_test_fixture.py EXTRACTED_GROUPS equip-buffs.bin`, then `out/tests.exe PATH_TO_GAME_EXE equip-buffs.bin` to check the base-game and DLC horseshoe records.
- **Mining Helmet and Bank** — Run source/src/build.cmd in the respective mod directories.
- **Healthbar** — Run source/native/build.cmd from the Healthbar mod. For each variant, run tooling/build_data_b27279318.py with --recipe pointing to its JSON in source/profiles/b27279318, --current pointing to clean extracted 2.07.00 groups, --previous-game to the extracted 26949954 groups, --previous to the corresponding Healthbar 6.2 ZIP, --asi to Healthbar Visibility.asi and --output to the new ZIP. The recipe filenames identify the previous Nexus file IDs. Git must be available to merge the HUD markup.
- **Alden** — Run source/native/prepare_b27279318.py with --variant regular or dlc, --ui pointing to the clean npcstorebuyview2_game.uibinary, --previous-fixtures pointing to the matching build 26776744 native fixtures, --minhook to the vendored MinHook source and --output to a build directory. Run build_runtime.cmd there. Then run tooling/build_data_b27279318.py with --recipe pointing to regular.json or dlc.json in source/profiles/b27279318, --current to clean extracted 2.07.00 groups, --previous to archive 24946 or 24947 respectively, --asi to Alden Category Tabs.asi, --parser to a compatible dmm_parser.pyd and --output to the new ZIP. Install Python lz4 and use the Python version supported by the parser.

The five data/UI ZIPs were reproduced byte-for-byte with the release binaries. Native helper diagnostic banners can identify an earlier iteration when only the packaging changed. Use the release checksum to identify the full ZIP.

## Healthbar 6.2 for Steam 27031466

From `mods/healthbar-always-on/source`, run `native/build.cmd` with the x64 MSVC toolchain. It runs the target-selection and death tests and builds `native/out/Healthbar Visibility.asi`.

Run `python build_healthbar_b27031466.py --previous PREVIOUS_ZIP --retail HUD_DIR --helper "native/out/Healthbar Visibility.asi" --output RELEASE_ZIP` once per variant. Use the archived Classic 6.1 (Nexus file 24419), Vanilla Multitarget 6 (23845) or Caites Multitarget 6 (23844) ZIP. Place the clean build 27031466 files `subtitletagview.html`, `subtitletagview_game.uibinary` and `subtitletagview_component_game.uibinary` together in HUD_DIR. The recipe checks the input hashes. For the older 26949954 helper, use the source at tag `healthbar-classic-v6.1`.

## Alden Shop and Mining Helmet for Steam 27031466

Mining Helmet builds with its existing source/src/build.cmd. For each Alden edition, run native/prepare_b27031466.py with the same inputs as the 26949954 native build below and execute build_runtime.cmd in its output folder. The hotfix uses the same clean buy UI and 26776744 UI fixtures.

Run source/build_data_b27031466.py with --variant regular or dlc, --current pointing to the latest extracted game groups, --previous pointing to the matching 26949954 release ZIP (Nexus file 23837 or 23839), --parser pointing to a compatible dmm_parser.pyd, --asi pointing to the new category helper, and --output pointing to the desired ZIP. This step updates the Traditional Chinese localization and packages the edition-specific manifest and helper.

## Build 26949954 · Crimson Desert 2.06.00

Use the x64 MSVC toolchain. Bank and Mining build with their respective source/src/build.cmd scripts. Use source/native/build.cmd for Healthbar. For the two mount variants, run tooling/prepare_mount_fixture_b26949954.py with --exe pointing to the installed game executable. Then run tooling/build_allstats_204.cmd and tooling/build_speed_204.cmd. Steelheart's field patch is in its steelheart-v12 recipe directory.

For Alden, run source/native/prepare_b26949954.py for each edition. Supply --variant regular or dlc, --ui pointing to the clean current npcstorebuyview2_game.uibinary, --previous-fixtures pointing to the matching 26776744 native fixtures, --minhook pointing to the MinHook source and --output pointing to a build folder. Run build_runtime.cmd in that folder. To generate the complete ZIP, run source/build_data_b26949954.py with --variant, --current (clean extracted groups), --previous (Nexus 22278 for regular or 22275 for DLC), --parser (DMM 5.3.2 dmm_parser.pyd), --asi and --output. Install Python lz4 and use a Python runtime compatible with the supplied DMM parser.

For Healthbar, run source/build_healthbar_b26949954.py with --current (clean extracted groups 0008 and 0012, including ui/bin__), --parser, --asi and --output (a directory). It generates and verifies all three variants.

The published plugins are the binaries tested in game. Some diagnostic banners retain development labels, including v5 in the Healthbar helper. Use the package version and SHA-256 to identify the release.

## Build 26776744

Use the Visual Studio x64 C++ toolchain. Bank builds with its source/src/build.cmd. Steelheart's DMM patch is in the mount mod's recipes/steelheart-v11 directory.

For Alden, run native/prepare_b26776744.py with the same inputs as the previous native recipe below, substituting the build 26776744 EXE and current extracted shop UI. Run build_runtime.cmd inside the generated directory. The regular and DLC profiles each include their own offer catalog and guarded item prices.

Run build_data_b26776744.py from the Alden source directory with --variant regular or dlc, --previous (Nexus file 21020 or 21021, respectively), --current (current extracted group tree), --parser (dmm_parser.pyd), --asi (rebuilt helper) and --output (destination ZIP). The script checks every package member against its release hash. Both ZIPs were independently reproduced using these recipes.

## Previous build 26636972 — 13 November 2026

These instructions supersede the historical sections below. Public native payloads retain the tested candidate bytes, including diagnostic `-test` suffixes. Version labels and user instructions are finalized in the release ZIPs. A different compiler or rebuild is not automatically byte-identical.

Use Visual Studio C++ x64 tools. Bank and Mining use their existing `source/src/build.cmd`; Healthbar uses `source/native/build.cmd`. Both Mount variants use the commands below. All source includes the current guarded profile in `tooling/native/profiles_26636972.hpp`.

```powershell
python tooling/prepare_mount_fixture_b26636972.py --exe <local-b26636972-exe>
tooling/build_allstats_204.cmd
tooling/build_speed_204.cmd
```

The local generator validates the full EXE hash before extracting the native continuation into an ignored header. Both public mount regressions run 1,354 checks using semantic fixtures and the actual native notification continuation. Mount implementation scope is the stat UI/cache; actual movement effects are unproven.

Alden: run `mods/alden-all-in-one-progression-shop/source/native/prepare_b26636972.py` with `--variant regular` or `dlc`, `--exe`, `--ui` (current extracted npcstorebuyview2_game.uibinary), `--legacy-augmented` (previous locally generated vanilla_expected.bin for No DLC 17.3.4 / DLC 17.4.3), `--legacy-better` (previous Better Inventory fixture, used only for rejection), `--minhook` (licensed source tree) and a new empty `--output` directory. Then run `build_runtime.cmd` inside that output. Generated private UI/code arrays and fixtures must not be committed. The generator asserts all output hashes, exercises the current schema and preserves the tested runtime source. The old shared `build_runtime_shop.py` remains a historical build recipe, not the current release entry point.

Data recipes:

- `mods/alden-all-in-one-progression-shop/source/build_data_b26636972.py --inputs <extract-root> --parser <dmm_parser.pyd> --previous-regular <17.3.4.zip> --previous-dlc <17.4.3.zip> --output <local-output>`. Requires the DMM parser extension and `lz4`. The input root contains `current/<group>/...` and `raw/base/<group>/...`, `raw/dlc/<group>/...`. Input SHA-256 manifests reject other builds. Output data needs the matching current category ASI; no full game data is stored in Git.
- `mods/healthbar-always-on/source/build_data_b26636972.py --current <current-extracted-root> --previous-downloads <old-v4-download-directory> --output <local-output>`. Prior files are named `2406_19042.zip`, `2406_19043.zip`, `2406_19044.zip`. Add the built helper only to the two Multitarget styles. Requires current skill, character and original UI inputs; exact hashes are recorded alongside the script.

Nexus ZIPs were downloaded again and matched all nine archive SHA-256 values. [Release notes](../releases/mods-b26636972.md) distinguish author confirmation from automated validation. Alden/Healthbar complete data/UI overlays remain Nexus-only. Steelheart v10 is unchanged. Better Mount Movement and Bank Save Patcher are excluded.

---

# Build and validation

## Steam build 26361232 release and remaining candidates

Bank, All Stats and Vanilla Multitarget were confirmed working through DMM 4.6.4
on build 26361232 on 2 November 2026. Mining remains a candidate. Speed Only v13 is also published after 1,135 host checks and a fresh current-build resolver check; its separate gameplay confirmation is pending.
Classic/Caites have current data/style/host validation but no separate current-build gameplay test. Published releases below retain
their historical validation claims; rebuilding this source does not reproduce
those historical binaries.

The five native build commands listed below now produce stable ASI filenames.
They share `native/resolver.hpp` and `native/profiles_26361232.hpp`. Build and run
the additional resolver checks against a locally installed or copied executable:

```bat
tooling\native\build_tests.cmd
tooling\native\out\resolver_tests.exe "<path-to-build-26361232>\CrimsonDesert.exe"
tooling\native\out\resolver_tests.exe "<path-to-build-26329202>\CrimsonDesert.exe" previous
```

The test maps a private, non-executable copy. It validates all four resolver plans,
changed code, ambiguous matches, call/global references, RTTI/vtable identity,
our Mount/Healthbar hook coexistence, malformed input and rebased data pointers.
It does not execute game code. On the previous build, Bank must refuse the old
object layout; Mount, Mining and the Healthbar helper still resolve. The new
Healthbar **data packages** are specific to build 26361232.

Resolution uses unique normalized code fingerprints and structural references,
not fixed addresses or an unconditional bypass of the executable hash. Function
address displacements may move; opcodes, field offsets and constants must match.
Bank was adapted to the new records/count fields at 0x130/0x138. A changed or
ambiguous plan disables that ASI before hooks are installed. Other mods changing
the same validated functions can still prevent resolution. This improves
resilience to address shifts, not arbitrary game changes.

Build all three Healthbar data variants from fresh vanilla inputs, then package:

```powershell
$env:PYTHONPATH = 'tooling'
python -m crimson_mod_tools.build_204 --game-version b26361232 --inputs <vanilla-root> --output dist/healthbar-data-b26361232 --mods healthbar
python -m crimson_mod_tools.verify_data_204 --game-version b26361232 --inputs <vanilla-root> --output dist/healthbar-data-b26361232 --expected-count 3
python tooling/package_candidates_b26361232.py --healthbar-data dist/healthbar-data-b26361232 --output dist/candidate-b26361232
```

`recipes/b26361232/native-candidates.json` records hashes of the validated local
binaries. A different rebuild must be validated before replacing those hashes.
The candidate packager produces four standalone ASI ZIPs and three complete
Healthbar ZIPs. The two Multitarget variants include `Healthbar Multitarget.asi`;
Classic Single Target has no helper. No loader DLL is bundled. Existing INI
settings should be preserved. AllStats and Speed Only are alternatives.

At the initial build-26361232 release, Alden v16 and Steelheart v9 retained their
byte-identical relevant inputs and all 503 patch preimages. Alden has since been
updated to v17.1 with an expanded catalog, localized tabs and the tab-input fix; see below.
Healthbar keeps the three existing UI styles and updates the skill overlay for
the current ability ID. Full game-data/UI packages remain local/Nexus-only under
the repository distribution policy.

## Published 2.04.02 releases (historical)

Published native release: Crimson Desert 2.04.02, Steam build 26329202. Build with Visual Studio C++ x64 tools and the Windows SDK:

```bat
mods\mining-helmet-always-on\source\src\build.cmd
mods\faster-bank-refresh-gold-and-bonds\source\src\build.cmd
tooling\build_allstats_204.cmd
tooling\build_speed_204.cmd
```

Each command runs its host tests. Mining covers configuration, lifecycle, camera/material handling and ore range; Bank covers scheduling, hooks and initialization; each mount variant has 1,135 checks. Exact-build native bytes/vtable slots were checked against the target executable. The author confirmed Mining, Bank and AllStats working in game on 31 October 2026. Speed-only's separate gameplay test is pending.

## Alden v17.1 — localized category shop and tab-input fix

The complete v17.1 package is published on [Nexus](https://www.nexusmods.com/crimsondesert/mods/2066?tab=files&file_id=19112).
It contains 567 items, eight category tabs and 15 language variants, and requires
both the DMM data mod and the bundled ASI. Build the native helper and its
callback tests with Visual Studio C++ x64 tools:

```bat
mods\alden-all-in-one-progression-shop\source\native\build.cmd
```

The source includes the fixed executable/UI hashes used by the published
package. The native tests cover loader/UI thread handoff, category membership,
purchase-record identity, shop reopening, other-merchant isolation and cleanup.
The source's `translations.json` and `aldencategorytabs.css` define the new labels
and their layout.

`recipes/alden-v17-b26361232/` records the exact manifest, ordered 567-item stock
list, category assignments and functional payload hashes. The complete game
tables and compiled UI overlays remain local/Nexus-only. The historical
`build_204 --mods alden` workflow below reconstructs the earlier 379-item catalog;
it does not generate the v17 compiled UI or localization additions.

The v17.1 fix sets the two compiled category keyguides to the normal native
press/release gate. `source/fix_tab_input.py` applies the scoped, hash-guarded
change to the v17 UI; `source/test_tab_input.py path/to/v17.zip` checks the patch
and refuses incompatible or already-patched inputs. The corresponding source
directory is `mods/alden-all-in-one-progression-shop/source/`.
`recipes/alden-v17.1-b26361232/` records the new manifest and payload hashes;
the v17 catalog, price patches, stock and translations remain unchanged.

See [release notes and checksums](../releases/alden-v17.1-b26361232.md) for the scope
of the author-confirmed game tests and the exact published package.

## Historical data recipes (Alden v16 / Steelheart v9)

Use Python 3.11+ and locally extracted, unmodified game files for the supported build. Keep the `0008/gamedata/binarystaticinfo__/bin` extraction paths. No original game inputs are distributed. The builder rejects unexpected hashes and preserves non-target records.

```powershell
$env:PYTHONPATH = 'tooling'
python -m crimson_mod_tools.build_204 --game-version 2.04.02 --inputs <vanilla-root> --output dist/2.04.02-b26329202 --mods alden steelheart
python -m crimson_mod_tools.verify_data_204 --game-version 2.04.02 --inputs <vanilla-root> --output dist/2.04.02-b26329202 --expected-count 2
python -m unittest discover -s tooling/tests -v
```

Alden retains the ordered 379-item catalog and stock, changes only Store 3101, and validates 502 purchase-price edits. Steelheart changes the equipped horseshoes' stamina-regeneration buff from level 4 to 20. Both passed DMM 4.5.1 mount and author gameplay checks.

## Release packaging

```powershell
python tooling/package_release_20402.py --output dist/release-2.04.02-b26329202
```

The packager requires the approved native binary hashes and every functional payload hash from the two validated data candidates. It updates release documentation without changing the tested payloads and writes six ZIPs plus SHA256SUMS.txt. Candidate documentation may differ after tooling edits; changed functional payload hashes require new validation. A fresh compiler/toolchain can produce different native bytes and needs its own validation.

GitHub hosts the four native ZIPs and the Steelheart manifest-only ZIP. Alden's complete modified table overlay is distributed through Nexus; its recipes/build source and all six package hashes are recorded here. Healthbar is not part of this release. `package_native_release.py` retains the historical 2.04.00 packager.

## Healthbar v3

Healthbar is published separately for the same game build. Keep the extracted `0012/ui/xml/gamemain/play` UI files as well as the current `0008` tables. Build the helper with Visual Studio C++ x64 tools:

```bat
mods\healthbar-always-on\source\native\build.cmd
```

Build and validate the three data variants, then combine them with the validated helper:

```powershell
$env:PYTHONPATH = 'tooling'
python -m crimson_mod_tools.build_204 --game-version 2.04.02 --inputs <vanilla-root> --output dist/healthbar-data --mods healthbar
python -m crimson_mod_tools.verify_data_204 --game-version 2.04.02 --inputs <vanilla-root> --output dist/healthbar-data --expected-count 3
python -m crimson_mod_tools.package_healthbar_204 --data-dir dist/healthbar-data --native mods/healthbar-always-on/source/native/out/Healthbar_Multitarget_NativeFix2_2.04.02_b26329202.asi --output dist/healthbar-complete
```

The combined packager checks the native and UI hashes, preserves all data payloads and character patches, and places the native helper at the ZIP root with a readable filename. Each ZIP has one real JSON manifest; diagnostic reports use `.txt`. There are no nested archives or bundled loader DLLs. An alternate compiler may produce different native bytes; validate them before changing the accepted hash.

Vanilla Multitarget and Classic were confirmed in game; Caites preserves the previously confirmed compact UI payloads and native patch. DMM 4.5.1 imported the combined package, deployed the helper and activated it in-game. These three full game-data/UI packages are distributed on Nexus. GitHub contains the source, recipes, helper and hashes.

## Promote validated b26361232 payloads

Run python tooling/package_release_b26361232.py --candidates dist/candidate-b26361232 --output dist/release-b26361232. The approval record limits publication to Bank, All Stats and three Healthbar variants. Only README/validation metadata and Healthbar manifest version text change; all native/data/UI payloads must remain identical. The GitHub folder excludes complete game-data/UI packages.

Speed Only was subsequently authorized as a supplemental release. Run `python tooling/package_speed_release_b26361232.py --candidates dist/candidate-b26361232 --output dist/release-speed-b26361232`. Its separate approval records the passed technical checks and the pending gameplay test. The packager preserves the validated ASI exactly and emits a ZIP plus `SHA256SUMS-SpeedOnly.txt`, without replacing any existing release artifact.
