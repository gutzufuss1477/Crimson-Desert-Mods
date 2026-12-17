# Crimson Desert mods

Community mods by Blablup / gutzufuss1477 for **Crimson Desert**, Steam build **27471360**, with **DMM 5.6.4**.

| Mod | Current release |
|---|---|
| [Alden Shop](mods/alden-all-in-one-progression-shop/) | DLC 18.1.4 · No DLC 18.0.4 |
| [Mount stats and Steelheart](mods/real-infinite-horse-stamina-with-optional-lvl5-speed-for-all-hor/) | All Stats and Speed Only v17 · Steelheart v17 |
| [Healthbar Always On](mods/healthbar-always-on/) | Classic Single Target, Vanilla Multitarget and Caites Multitarget v6.6 |
| [Mining Helmet Always On](mods/mining-helmet-always-on/) | 1.6.4 |
| [Bank Refresh](mods/faster-bank-refresh-gold-and-bonds/) | 1.4.4 |

[Release notes and Nexus downloads](releases/mods-b27471360.md) · [GitHub release](https://github.com/gutzufuss1477/Crimson-Desert-Mods/releases/tag/mods-b27471360) · [Checksums](releases/mods-b27471360-SHA256SUMS.txt)

## Installation

Close the game, unmount and import each complete ZIP in DMM. For Alden choose one catalog and enable Alden Category Tabs. For Healthbar choose one style and enable Healthbar Visibility. Use either All Stats or Speed Only. Steelheart is an independent ASI that works with either display variant. Disable the old Steelheart data mod before enabling v17. Save custom INI settings when upgrading Bank or Mining Helmet. Mount and restart the game.

Alden requires the [Microsoft Visual C++ v14 x64 runtime](https://aka.ms/vc14/vc_redist.x64.exe). Alden and Healthbar use the file loader supplied with DMM 5.6.4. The standalone native plugins can also use an x64 ASI loader in the game’s bin64 folder.

You can keep the existing Healthbar 6.6, Mining Helmet 1.6.4, Steelheart v17, All Stats v17 and Speed Only v17 downloads.

## Future game updates

The ASIs check the specific game functions they use. A small update that moves compatible functions can keep working. Changes to logic, data layouts or UI assets can still require a new release. If a plugin stops working, include your Steam build, DMM version and the relevant plugin and mount logs in your report.

Full Alden and Healthbar data/UI packages are distributed on Nexus; GitHub contains owned source, recipes, hashes and eligible native-only assets. The obsolete Bank Save Patcher and experimental Better Mount Movement are excluded.

See [build instructions](tooling/README.md), [distribution](DISTRIBUTION.md), [security reporting](SECURITY.md) and [license scope](LICENSES.md).
