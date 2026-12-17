## Faster Bank Refresh - Gold and Bonds 1.4.4

Set separate countdowns for gold and active bond investments. Both default to 15 in-game minutes.

[Support my mods on Ko-fi](https://ko-fi.com/gutzufuss) — optional support helps me keep making updates.

## What changed in 1.4.4

This update restores both timers on Steam build 27471360. You can keep your previous Bank_Refresh.ini settings.

## Install or update with DMM


1. Close the game and unmount. Back up your custom Bank_Refresh.ini before removing the previous version. Remove duplicate manual copies and old BR04 or Bonds Test plugins.
2. Import the complete ZIP under ASI Mods and enable Bank Refresh. Keep your working x64 ASI loader and DmmRuntime.asi enabled.
3. Restore any custom settings in DMM, mount and restart the game.

For manual installation, place Bank_Refresh.asi and Bank_Refresh.ini beside CrimsonDesert.exe in bin64 with an x64 ASI loader. Use one installation method. The ZIP does not include a loader.

## Settings and timing

In Bank_Refresh.ini, each section has `Enabled=1` and `IntervalGameMinutes=15`. Enter whole numbers. A value of 60 means one in-game hour.

- `[BankRefresh]` controls gold. The interval can be 1 to 4,320 minutes.
- `[Bonds]` controls active bonds. The interval can be 1 to 10,080 minutes. Older INIs without this section leave bond timers unchanged.

Restart the game after changing the INI. Start and reinvest bonds manually. The game still determines payouts, risk and unlocks. After a gold cycle, the screen can briefly show dashes. A new bond can show seven days until the next bank check applies your interval.

## Compatibility and support

The plugin checks the game functions it uses. Small patches that move compatible code can keep working. Changes to the bank logic or data layout may require another update. You can check whether the plugin started in `%LOCALAPPDATA%\CrimsonDesertMods\Bank_Refresh.status.txt`.

## Uninstall

Close the game, unmount, remove the plugin and remount. Shortened deadlines can be saved. Keep a pre-mod save backup if you want to restore the original deadlines.

[Source, release notes and checksums on GitHub](https://github.com/gutzufuss1477/Crimson-Desert-Mods).
## Credits

Thanks to Jicku12x and c47n1p for requesting bond support, the MinHook contributors and ThirteenAG for Ultimate ASI Loader.

[Downloads, release notes and checksums](../../releases/mods-b27471360.md)
