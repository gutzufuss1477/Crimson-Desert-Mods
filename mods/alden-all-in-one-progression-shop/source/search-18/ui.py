"""Generate localized controls and the two supported compiled buy screens."""
import copy
import lz4.block
from inputs import *
import ui_schema_b26636972 as legacy
from ui_schema_26949954 import Reader, encode, strings, number

SEARCH = dict(ara='بحث', eng='Search', fre='Recherche', ger='Suche', ita='Cerca',
              jpn='検索', kor='검색', pol='Szukaj', rus='Поиск', tur='Ara',
              **{'por-br':'Buscar','spa-es':'Buscar','spa-mx':'Buscar','zho-cn':'搜索','zho-tw':'搜尋'})
GEAR = 'UI_AldenCategory_GearIII'
QUERY = 'UI_AldenCategory_Search'
WEAPONS = 'UI_AldenCategory_DlcWeapons'
WEAPON_LABEL = dict(ara='أسلحة DLC', eng='DLC Weapons', fre='Armes DLC', ger='DLC-Waffen',
                    ita='Armi DLC', jpn='DLC武器', kor='DLC 무기', pol='Broń DLC',
                    rus='Оружие DLC', tur='DLC Silahları',
                    **{'por-br':'Armas DLC','spa-es':'Armas DLC','spa-mx':'Armas DLC',
                       'zho-cn':'DLC武器','zho-tw':'DLC武器'})
PREFIX = strings(['!cpp-none','alden-category-bar','inherit-pickable'])

def refresh_labels(files, variant):
    """Keep the current game's UI text and carry over only Alden's own labels."""
    recipe = ROOT.parent / 'profiles/b27311695' / (variant + '.json')
    keys = set(json.loads(recipe.read_text(encoding='utf8'))['labelKeys'])
    paths = [BIN + 'localstringinfo.staticinfo' + suffix for suffix in ('header', 'body')]
    prior_h, prior_b, _ = parser.named_to_legacy(*(files['files/' + p] for p in paths))
    prior = parser.parse_table('localstringinfo', prior_b, prior_h)
    additions = [r for r in prior if r['key'] in keys]
    assert len(additions) == len(keys)
    h, b, side = parser.named_to_legacy(*((RETAIL / p).read_bytes() for p in paths))
    current = parser.parse_table('localstringinfo', b, h)
    assert keys.isdisjoint(r['key'] for r in current)
    header = bytearray(struct.pack('<H', len(current) + len(additions)) + h[2:])
    body = bytearray(b)
    for row in additions:
        header.extend(struct.pack('<II', row['key'], len(body)))
        body.extend(parser.serialize_table('localstringinfo', [row]))
    packed = parser.named_from_legacy(bytes(header), bytes(body), side)
    assert parser.named_to_legacy(*packed)[:2] == (bytes(header), bytes(body))
    for path, data in zip(paths, packed):
        files['files/' + path] = data

    labels = {str(r['game_string']['index']) for r in additions}
    assert len(labels) == len(keys)
    for path, data in files.items():
        if not path.endswith('.paloc'):
            continue
        clean = (RETAIL / path[6:]).read_bytes()
        base = parser.parse_paloc_bytes(clean)
        extra = [r for r in parser.parse_paloc_bytes(data) if r['string_key'] in labels]
        assert labels == {r['string_key'] for r in extra} and len(extra) == len(labels)
        assert labels.isdisjoint(r['string_key'] for r in base)
        plain = parser.serialize_paloc(base + extra)
        block = lz4.block.compress(plain, store_size=False)
        prefix = bytearray(clean[:512])
        struct.pack_into('<II', prefix, 9, len(block), len(plain))
        files[path] = bytes(prefix) + block
        assert parser.parse_paloc_bytes(files[path]) == base + extra


def localize(files,dlc):
    path = 'files/'+BIN+'localstringinfo.staticinfo'
    h,b,extra = parser.named_to_legacy(files[path+'header'],files[path+'body'])
    rows = parser.parse_table('localstringinfo',b,h)
    keys = {row['key'] for row in rows}
    def loc(name):
        # Game hash IDs of the four localization keys used here.
        return {'UI_AldenCategory_Abyss':1298622069, GEAR:363568137,
                QUERY:3373880152, WEAPONS:1436661283}[name]
    assert loc('UI_AldenCategory_Abyss') in keys
    controls=[GEAR,QUERY]+([WEAPONS] if dlc else [])
    nh = bytearray(struct.pack('<H',len(rows)+len(controls))+h[2:])
    nb = bytearray(b)
    additions = []
    for name in controls:
        key = loc(name)
        assert key not in keys
        keys.add(key)
        index = (key<<32)|0xb0
        entry = dict(key=key,is_visible=1,is_blocked=0,string_key='',
                     game_string=dict(category=11,default=str(index),index=index))
        nh.extend(struct.pack('<II',key,len(nb)))
        nb.extend(parser.serialize_table('localstringinfo',[entry]))
        additions.append(str(index))
    h,b = parser.named_from_legacy(bytes(nh),bytes(nb),extra)
    assert parser.named_to_legacy(h,b)[:2]==(bytes(nh),bytes(nb))
    files[path+'header'], files[path+'body']=h,b
    seen=set()
    for path in files:
        if not path.endswith('.paloc'):
            continue
        lang=Path(path).parent.name
        seen.add(lang)
        data=files[path]
        records=parser.parse_paloc_bytes(data)
        before={r['string_key']:r['string_value'] for r in records}
        assert not set(additions)&before.keys()
        abyss=before[str((loc('UI_AldenCategory_Abyss')<<32)|0xb0)]
        labels=[abyss+' III',SEARCH[lang]]
        if dlc:
            labels.append(WEAPON_LABEL[lang])
        records.extend(dict(unk_id=11,string_key=k,string_value=v) for k,v in zip(additions,labels))
        plain=parser.serialize_paloc(records)
        compressed=lz4.block.compress(plain,store_size=False)
        head=bytearray(data[:512])
        struct.pack_into('<II',head,9,len(compressed),len(plain))
        out=bytes(head)+compressed
        assert parser.parse_paloc_bytes(out)==records
        files[path]=out
    assert seen==SEARCH.keys()

def edit_template():
    # Both title and modal text inputs have this exact compiled node kind.
    data=(LANGUAGES/'bin__/titleview_game.uibinary').read_bytes()
    r=Reader(data)
    r.pos=data.index(strings(['cpp-title-view-edit-id','font-text-minor-white','inherit-pickable','title-view-create-input']))
    node=r.node()
    assert node.id=='EditPanel' and node.flags==bytes([3,0,0]) and data[node.start:r.pos]==encode(node)
    return node

def controls(data,total,gear_count,weapon_count):
    r=Reader(data)
    r.pos=data.index(PREFIX)
    bar=r.node()
    assert encode(bar)==data[bar.start:bar.end]
    tabs=bar.children[-1].children
    assert len(tabs) in (9,10)
    gear=copy.deepcopy(tabs[1])
    gear.children[0].names[1]=GEAR
    gear.children[1].optional[2]=[str(gear_count)]
    tabs.insert(2,gear)
    if weapon_count:
        weapons=copy.deepcopy(tabs[-1])
        weapons.children[0].names[1]=WEAPONS
        weapons.children[1].optional[2]=[str(weapon_count)]
        tabs.append(weapons)
    tabs[0].children[1].optional[2]=[str(total)]
    for i,tab in enumerate(tabs):
        tab.names[0]=f'AldenCategory{i}'
        tab.css[1]=f'alden-tab-{i}'
        tab.children[0].names[0]=f'AldenCategoryLabel{i}'
        tab.children[1].names[0]=f'AldenCategoryCount{i}'
    assert sum(int(t.children[1].optional[2][0]) for t in tabs[1:])==total
    # A real header receives the existing game key guides and checked state.
    # Keep the edit outside the checkbox so clicks and IME still reach it.
    search=copy.deepcopy(tabs[-1])
    search.names[0]='AldenSearch'
    search.css[1]='alden-search'
    label=search.children[0]
    label.css[0]='alden-search-label'
    label.names[:2]=['AldenSearchLabel',QUERY]
    search.children=[label]
    tabs.append(search)
    edit=edit_template()
    edit.css=['alden-search-edit','font-text-minor-white','inherit-pickable']
    edit.names[0]='AldenSearchEdit'
    edit.attrs=[('maxlength','96')]
    bar.children.append(edit)
    return b'\1'+encode(bar)

def build_ui(src,dest,files,stats,version):
    dlc=bool(stats['weapons'])
    localize(files,dlc)
    css_path,=[k for k in files if k.endswith('.css')]
    old_css=files[css_path].decode('utf-8-sig').encode()
    # Keep both rows inside the game's 770px bar, including 4px margins.
    widths=([90,82,104,164,78,102,108], [112,112,92,52,130]) if dlc else (
            [100,104,118,194,100,120], [105,112,112,106])
    first,second=widths
    assert sum(first)+4*len(first)<=770<sum(first)+4*len(first)+second[0]
    edit_left=sum(second)+4*len(second)+100
    assert 760-edit_left>=140
    rules='\n'.join(f'.alden-tab-{i} {{ width: {w}px; }}' for i,w in enumerate(first+second))
    css=(ROOT/'native/tabs.css').read_text().replace('/* widths */',rules)
    css=css.replace('EDIT_LEFT',str(edit_left)).replace('EDIT_WIDTH',str(760-edit_left))
    css=css.replace('\n','\r\n').encode()
    files[css_path]=b'\xef\xbb\xbf'+css
    header=(src/'runtime_generated.hpp').read_text()
    def replace(name,val):
        nonlocal header
        header,n=re.subn(r'(char '+name+r'\[\]=)"[^"]+";',lambda m:m[1]+'"'+val+'";',header)
        assert n==1
    replace('Version',f'Alden Category Tabs {version} / in-menu search and Abyss III')
    replace('CssHash',sha(files[css_path]))
    legacy.configure_events((src/'fixtures/vanilla.bin').read_bytes())
    sizes=set()
    for kind in ('vanilla','better'):
        before=(src/f'fixtures/{kind}.bin').read_bytes()
        old=(src/f'fixtures/{kind}_expected.bin').read_bytes()
        if kind=='vanilla':
            assert before==(RETAIL/'0012/ui/bin__/npcstorebuyview2_game.uibinary').read_bytes()
        result=old
        for idx in [1,4]:
            pattern=r'(unsigned char '+kind+'_to_'+str(idx)+r'\[\]=\{)(.*?)(\};)'
            m=re.search(pattern,header,re.S)
            prev=bytes.fromhex(' '.join(re.findall(r'0x([0-9a-f]{2})',m[2])))
            if idx==1:
                new=controls(old,stats['offers'],len(stats['gear']),len(stats['weapons']))
            else:
                assert prev.endswith(old_css) and number(len(prev)-4)==prev[:4]
                style=prev[4:-len(old_css)]+css
                new=number(len(style))+style
            assert result.count(prev)==1
            result=result.replace(prev,new)
            header=header[:m.start(2)]+','.join(f'0x{x:02x}' for x in new)+header[m.end(2):]
        sizes.add(len(result)-len(before))
        replace(kind.title()+'OutputHash',sha(result))
        (dest/f'fixtures/{kind}_expected.bin').write_bytes(result)
    delta,=sizes
    header=re.sub('AddedSize=[0-9]+;',f'AddedSize={delta};',header)
    (dest/'runtime_generated.hpp').write_text(header)
