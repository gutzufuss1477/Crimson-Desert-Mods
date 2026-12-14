"""Append offers without moving any existing stock or save identity."""
import base64
from inputs import *

def build_catalog(src,dest,files,variant,version,gear,weapons,names):
    rows = offers(src)
    existing = {k:i for i,k,dlc in rows}
    assert not {k for k,_ in gear.values()} & existing.keys()
    assert all(k in existing for k in gear)
    ordered = sorted(gear,key=existing.get)
    keys = [gear[k][0] for k in ordered]
    assert bool(weapons)==(variant=='dlc') and not weapons.keys() & (set(existing)|set(keys))
    first = rows[-1][0]+1
    assert first==max(i for i,k,d in rows)+1
    # The runtime ordinal is compact. The saved position has four holes left by
    # older releases. Both on-disk position fields use that persistent index.
    mod = json.loads(files['Alden Shop.json'])
    target, = mod['targets']
    op, = target['intents']
    assert (target['file'],op['key'],op['field'])==('storeinfo.pabgb',3101,'_blob_b64')
    old = base64.b64decode(op['new'],validate=True)
    prefix = struct.pack('<HQQ',3101,1000000,1000000)
    offsets = [x.start() for x in re.finditer(re.escape(prefix),old)]
    assert len(offsets)==len(rows) and offsets[0]==81 and offsets[-1]==len(old)-128
    by_id = {}
    for pos,(i,k,dlc) in zip(offsets,rows):
        assert struct.unpack_from('<II',old,pos+26)==(i,i)
        if k not in gear:
            continue
        row = old[pos:pos+118]
        assert struct.unpack_from('<I',row,18)==(99,)
        assert all(struct.unpack_from('<I',row,o)==(k,) for o in [43,93])
        by_id[k]=row
    out=bytearray(old[:-10])
    new_rows=[]
    prices=[]
    additions=[(by_id[k],*gear[k],False) for k in ordered]
    if weapons:
        pos=next(p for p,(_,_,dlc) in zip(offsets,rows) if dlc and struct.unpack_from('<I',old,p+18)==(1,))
        template=old[pos:pos+118]
        assert all(template[a:b]==by_id[ordered[0]][a:b] for a,b in [(0,18),(22,26),(34,43),(47,93),(97,118)])
        additions.extend((template,k,fields,True) for k,fields in weapons.items())
    for i,(source,key,fields,dlc) in enumerate(additions,first):
        chunk=bytearray(source)
        struct.pack_into('<II',chunk,26,i,i)
        for offset in [43,93]:
            struct.pack_into('<I',chunk,offset,key)
        out.extend(chunk)
        new_rows.append((i,key,dlc))
        prices.extend(fields)
    out.extend(old[-10:])
    total=len(rows)+len(new_rows)
    for at in (49,77):
        assert struct.unpack_from('<I',out,at)==(len(rows),)
        struct.pack_into('<I',out,at,total)
    assert out[81:len(old)-10]==old[81:-10] and out.count(prefix)==total
    op['new']=base64.b64encode(out).decode()
    mod['modinfo'].update(version=version,description=(
        f'{total} offers with in-menu search in 15 languages and a separate tab for {len(keys)} level III Abyss Gears. '
        + (f'{len(weapons)} DLC weapons in their own tab. Requires Charting the Unknown.' if weapons else 'Base game catalog.')))
    files['Alden Shop.json']=(json.dumps(mod,ensure_ascii=False,indent=2)+'\n').encode()
    current=table('storeinfo')
    want=current.replace({3101:bytes(out)})
    assert {k for k,r in current.by_key.items() if want.by_key[k].data!=r.data}=={3101}
    for _ in range(2):
        applied=parser.apply_intents('storeinfo',current.body,current.header,[op])
        assert [r['status'] for r in applied['outcomes']]==['applied']
        current=Table(applied['body'],applied['pabgh'] or current.header,2)
        assert (current.body,current.header)==(want.body,want.header)

    h=(src/'catalog_generated.hpp').read_text()
    old_tabs=int(re.search(r'TabCount = (\d+);',h)[1])
    assert old_tabs==(10 if variant=='dlc' else 9)
    h=h.replace(f'TabCount = {old_tabs};',f'GearTab = {old_tabs};\ninline constexpr std::size_t TabCount = GearTab+{1+bool(weapons)};')
    extra=('inline constexpr std::uint32_t WeaponItems[] = {'+','.join(map(str,weapons))+'};\n') if weapons else ''
    h=h.replace('OfferCount = ExtraStart + 2;',
                'GearStart = ExtraStart + 2;\ninline constexpr std::uint32_t GearItems[] = {'+
                ','.join(map(str,keys))+'};\ninline constexpr std::uint32_t WeaponStart = GearStart + sizeof(GearItems)/sizeof(*GearItems);\n'+
                extra+f'inline constexpr std::uint32_t OfferCount = WeaponStart + {len(weapons)};')
    h+=f'\nstatic_assert(alden::GearStart=={first});\n'
    (dest/'catalog_generated.hpp').write_text(h)
    shop=(src/'shop_data_generated.hpp').read_text()
    start=shop.index('};\ninline constexpr Price')
    end=shop.index('\n',start+3)
    old_prices=[(int(k),int(c),int(v),int(slot),tier=='true') for k,c,v,slot,tier in
                re.findall(r'\{(\d+)u,(\d+)u,(\d+)u,(\d+)u,(true|false)\}',shop[end:])]
    assert len(old_prices)==(1049 if variant=='dlc' else 797)
    rules=sorted(old_prices+prices,key=lambda x:(x[0],x[4],x[3]))
    shop=(shop[:start]+''.join('    {%du,%du,%s},\n'%(i,k,str(d).lower()) for i,k,d in new_rows)
          +shop[start:end]+'\n'+''.join('    {%du,%du,%du,%du,%s,%du},\n'%(k,c,v,slot,str(tier).lower(),11 if k in weapons else 1)
                    for k,c,v,slot,tier in rules)+'};\n}\n')
    shop=shop.replace('bool tier;','bool tier; unsigned levels;')
    # Keep the strict tier-count guard for every item, including the new
    # multi-level items. Only the first buy price is addressed by the runtime.
    runtime=(src/'shop_data.hpp').read_text()
    assert runtime.count('tiers.count!=1')==1
    (dest/'shop_data.hpp').write_text(runtime.replace('tiers.count!=1','tiers.count!=rule.levels'))
    (dest/'shop_data_generated.hpp').write_text(shop)
    assert offers(dest)==rows+new_rows
    item_table=table('iteminfo',variant=='dlc')
    unique=sorted(set(existing)|set(keys)|set(weapons))
    langs=list(names)
    search=['#pragma once','namespace alden::search {',
            f'inline constexpr unsigned LanguageCount={len(langs)};',
            f'inline constexpr unsigned German={langs.index("ger")};',
            'struct Entry { unsigned key; const wchar_t* names[LanguageCount]; };',
            'inline constexpr Entry Items[]={']
    for k in unique:
        assert struct.pack('<Q',(k<<32)|0x70) in item_table.by_key[k].data
        labels=[names[lang][k] for lang in langs]
        assert not any('\0' in label for label in labels)
        search.append('    {'+str(k)+', {'+', '.join('L'+json.dumps(s,ensure_ascii=False) for s in labels)+'}},')
    search+=['};','}']
    (dest/'names_generated.hpp').write_text('\n'.join(search)+'\n',encoding='utf-8')
    return dict(offers=total,unique_items=len(unique),gear=keys,weapons=list(weapons),prices=len(rules),
                languages=langs,item_names=len(unique)*len(langs),first_saved=first,
                store_sha256=sha(out),dmm_apply_twice=True)
