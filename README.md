# Crimson Desert mods

Community mods by Blablup / gutzufuss1477 for **Crimson Desert 2.07.00**, Steam build **27279318**, with **DMM 5.6.0**.

| Mod | Current release |
|---|---|
| [Alden Shop](mods/alden-all-in-one-progression-shop/) | DLC 17.4.17 · No DLC 17.3.14 |
| [Mount stats and Steelheart](mods/real-infinite-horse-stamina-with-optional-lvl5-speed-for-all-hor/) | All Stats and Speed Only v17 · Steelheart v16 |
| [Healthbar Always On](mods/healthbar-always-on/) | Classic Single Target, Vanilla Multitarget and Caites Multitarget v6.5 |
| [Mining Helmet Always On](mods/mining-helmet-always-on/) | 1.6.3 |
| [Bank Refresh](mods/faster-bank-refresh-gold-and-bonds/) | 1.4.3 |

[Release notes, individual Nexus downloads and test results](releases/mods-b27279318.md) · [GitHub release](https://github.com/gutzufuss1477/Crimson-Desert-Mods/releases/tag/mods-b27279318) · [Checksums](releases/mods-b27279318-SHA256SUMS.txt).

## Installation

Close the game, unmount and import each complete ZIP in DMM. For Alden choose one catalog and enable Alden Category Tabs. For Healthbar choose one style and enable Healthbar Visibility. Use either All Stats or Speed Only. Steelheart is an independent ASI that works with either display variant. Disable the old Steelheart data mod before enabling v16. Save custom INI settings when upgrading Bank or Mining Helmet. Mount and restart the game.

Alden requires the [Microsoft Visual C++ v14 x64 runtime](https://aka.ms/vc14/vc_redist.x64.exe). Alden and Healthbar use the file loader supplied with DMM 5.6.0. The standalone native plugins can also use an x64 ASI loader in the game’s bin64 folder.

## Future game updates

Bank and the two mount display variants check the native code they use and can tolerate some address shifts. Alden, Healthbar Visibility, Steelheart and Mining Helmet check the exact game executable and require reassessment after an executable update.

Full Alden and Healthbar data/UI packages are distributed on Nexus; GitHub contains owned source, recipes, hashes and eligible native-only assets. The obsolete Bank Save Patcher and experimental Better Mount Movement are excluded.

See [build instructions](tooling/README.md), [distribution](DISTRIBUTION.md), [security reporting](SECURITY.md) and [license scope](LICENSES.md).
