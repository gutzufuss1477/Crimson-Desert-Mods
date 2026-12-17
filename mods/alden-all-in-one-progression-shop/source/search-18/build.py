"""Build both Alden DMM release packages from the shared source and installed language files."""
from inputs import *
from catalog import build_catalog
from ui import build_ui, refresh_labels
import shutil
import subprocess
import pefile

VERSIONS={'regular':'18.0.4','dlc':'18.1.4'}
PLUGIN='Alden Category Tabs.asi'

def build(variant,gear,weapons,names):
    version=VERSIONS[variant]
    src=BASE/f'alden-{variant}/native'
    dest=OUTPUT/f'build/alden-{variant}/native'
    shutil.copytree(src,dest,dirs_exist_ok=True,ignore=shutil.ignore_patterns('out','__pycache__'))
    shutil.copytree(ROOT/'native',dest,dirs_exist_ok=True,ignore=shutil.ignore_patterns('__pycache__'))
    shutil.copy2(ROOT/f'{variant}_profile.hpp',dest/'profile_generated.hpp')
    tooling=OUTPUT/'build/tooling/native'
    tooling.mkdir(exist_ok=True,parents=True)
    shutil.copy2(ROOT/'alden_27471360.hpp',tooling)
    shutil.copy2(TOOLING/'native/resolver.hpp',tooling)
    files=package(variant)
    refresh_labels(files,variant)
    stats=build_catalog(src,dest,files,variant,version,gear,weapons,names)
    build_ui(src,dest,files,stats,version)
    (dest/'version_generated.h').write_text(
        '#pragma once\n#define ALDEN_FILE_VERSION '+version.replace('.',',')+
        ',0\n#define ALDEN_FILE_FLAGS 0\n#define ALDEN_VERSION_TEXT "'+version+'\\0"\n')
    if variant=='dlc':
        h=dest/'catalog_generated.hpp'
        h.write_text('#define ALDEN_DLC 1\n'+h.read_text())
    # Exercise the exact expanded stock, plus the earlier captured sparse cases.
    test=dest/'catalog_tests.cpp'
    text=test.read_text()
    actual=','.join('{%du,%du,%du}'%(key,ordinal,saved)
                    for ordinal,(saved,key,flag) in enumerate(offers(dest)))
    text=text.replace('    previous_tests_main();','    previous_tests_main();\n'
        '    static constexpr ActualRow Current[]={'+actual+'};\n'
        '    run_case(Current,static_cast<unsigned>(std::size(Current)));\n'
        '    std::puts("PASS: expanded catalog with stable indices and all native records.");')
    test.write_text(text.replace('current full catalog','legacy full catalog'))
    subprocess.run([str(dest/'build_runtime.cmd')],cwd=dest,check=True)
    native=(dest/'out'/PLUGIN).read_bytes()
    pe=pefile.PE(data=native,fast_load=True)
    assert pe.FILE_HEADER.Machine==0x8664 and pe.is_dll() and sha(native)!=sha(files[PLUGIN])
    assert b'SEARCH: native Alden text input bound' in native
    assert 'Zerstörung III'.encode('utf-16-le') in native
    assert b'DialogBox' not in native and b'CreateWindow' not in native
    assert b'xinput' not in native.lower() and b'alden-search-count' not in native
    files[PLUGIN]=native
    title=json.loads(files['Alden Shop.json'])['modinfo']['title']
    info='Requires Charting the Unknown. Includes a separate tab for 25 DLC weapons.' if weapons else 'Base game catalog. Also usable with the expansion installed.'
    files['README.txt']=f"""{title} {version} | Crimson Desert, Steam build 27471360
{stats['offers']} offers. {info}

Use DMM 5.6.4 or later with the x64 ASI loader and the Visual C++ v14 x64 runtime.
Close the game. Unmount and remove your previous Alden version in DMM.
Import ONE full ZIP. Enable the shop under Mods and Alden Category Tabs
under ASI Mods. Mount and restart the game.

At Alden, click the text field next to Search. Type a name or part of
one in any of the 15 game languages. You can also enter an item ID.
German umlauts also match ae, oe and ue. Try Zerstörung or Zerstoerung.
Search is also the last tab. From All, move one tab left to search all items.
Release Z or C to type. F3 requests keyboard focus on the Search tab if needed.
Search uses keyboard and mouse only. Category navigation retains the game controls.
Switch back to All or a category to keep the filter and browse the results.
Select All for a shop-wide search. Delete the text to remove the filter.
Reopening the shop resets it. The Abyss III tab has 41 level III gears.
The 1 Copper catalog prices are shared for the rest of the session.

For diagnostics see bin64/Alden Category Tabs.asi.log.
Blablup / gutzufuss1477. See included licenses.
""".replace('\n','\r\n').encode()
    target=OUTPUT/'packages'/(title.replace(' ','_')+f'_{version}.zip')
    target.parent.mkdir(exist_ok=True)
    tmp=target.with_suffix('.tmp')
    with zipfile.ZipFile(tmp,'w') as z:
        for name,content in sorted(files.items()):
            assert '..' not in Path(name).parts and not Path(name).is_absolute()
            z.writestr(zipfile.ZipInfo(name,(2026,12,17,12,0,0)),content,compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(tmp) as z:
        assert z.testzip() is None and all(z.read(n)==v for n,v in files.items())
        assert set(z.namelist())==set(package(variant))
    tmp.replace(target)
    stats.update(version=version,archive=target.name,sha256=sha(target.read_bytes()),plugin_sha256=sha(native),
                 runtime_in_game=False,ui_grids=['vanilla','better'])
    print(target,flush=True)
    return stats

if __name__=='__main__':
    if not __debug__:
        raise RuntimeError('Run with assertions enabled')
    base,dlc=table('iteminfo'),table('iteminfo',True)
    gear=gear_items(base,dlc)
    weapons=dlc_weapons(base,dlc)
    keys={key for v in VERSIONS for i,key,flag in offers(BASE/f'alden-{v}/native')}
    keys.update(k for k,_ in gear.values())
    keys.update(weapons)
    names=translated_names(keys)
    result={v:build(v,gear,weapons if v=='dlc' else {},names) for v in VERSIONS}
    assert result['dlc']['gear']==result['regular']['gear']
    (OUTPUT/'checks.json').write_text(json.dumps(result,indent=2)+'\n')
