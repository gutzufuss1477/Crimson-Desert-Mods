# Building Alden Shop 18.1.4 and 18.0.4

The build creates both ZIPs. Use Windows x64, MSVC with the Windows SDK, Python matching your local DMM parser, lz4 and pefile. Run with Python assertions enabled. The package builder reuses the version 17 preparation script, then generates the new offers, translations, lookup tables and UI from local inputs.

From this directory, run the following command with your own input paths.

~~~powershell
python build.py --retail C:/Inputs/groups --languages C:/Inputs/text --previous C:/Inputs/zips --fixtures C:/Inputs/26776744 --minhook C:/Inputs/minhook --parser-dir C:/Inputs/parser --output C:/Output/Alden18
~~~

- The retail folder holds the extracted Steam 27471360 groups. Keep the base and dlc/dlc_01 directory trees, including group 0008 static info and group 0012 shop UI. Include the 15 original localstringinfo.paloc files under their extracted paths in groups 0019 through 0033. The build copies only Alden’s labels into the current text tables.
- The text folder holds bin__/titleview_game.uibinary and one item.paloc per language folder. The 15 directory names are listed in inputs.py. Use the original decoded files from the same build.
- Place [No DLC 17.3.15](https://www.nexusmods.com/crimsondesert/mods/2066?tab=files&file_id=27236) and [DLC 17.4.18](https://www.nexusmods.com/crimsondesert/mods/2066?tab=files&file_id=27237) in the ZIP directory. Use the filenames Alden_Shop_No_DLC_17.3.15.zip and Alden_Shop_DLC_17.4.18.zip. The builder checks both hashes.
- Provide the two sets of build 26776744 fixtures under alden-regular/native/fixtures and alden-dlc/native/fixtures, each with vanilla.bin and vanilla_expected.bin. Use the local files from the earlier Alden build.
- Point --minhook to MinHook source containing src/hook.c, include/MinHook.h and LICENSE.txt. Point --parser-dir to the directory containing a compatible dmm_parser.pyd.

Use a dedicated output directory. The native build runs the shop UI, stock, price and text input tests before packaging. The ZIP files appear under packages and checks.json contains the catalog totals and hashes. The release archives were independently rebuilt byte for byte with the same toolchain. Keep game data and generated translation headers local.
