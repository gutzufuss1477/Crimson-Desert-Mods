"""Read the two known-good DMM packages and the local game's translated item names."""
from pathlib import Path
import hashlib
import json
import re
import struct
import sys
import zipfile

ROOT = Path(__file__).resolve().parent
import argparse
import subprocess

ap=argparse.ArgumentParser(description='Build Alden Shop 18 from local game files and both earlier packages.')
for field in ('retail','languages','previous','fixtures','minhook','parser-dir','output'):
    ap.add_argument('--'+field, type=Path, required=True)
args=ap.parse_args()
RETAIL=args.retail.resolve()
LANGUAGES=args.languages.resolve()
OUTPUT=args.output.resolve()
BASE=OUTPUT/'previous'
BIN='0008/gamedata/binarystaticinfo__/bin/'
TOOLING=ROOT.parents[3]/'tooling'
for variant in ('regular','dlc'):
    folder='alden-'+variant+'/native'
    subprocess.run([sys.executable,ROOT.parent/'native/prepare_b27311695.py',
                    '--variant',variant,'--ui',RETAIL/'0012/ui/bin__/npcstorebuyview2_game.uibinary',
                    '--previous-fixtures',args.fixtures/folder/'fixtures','--minhook',args.minhook,
                    '--output',BASE/folder],check=True)
sys.path[:0]=[str(args.parser_dir),str(TOOLING),str(BASE/'alden-dlc/native')]
import dmm_parser as parser
from crimson_mod_tools.staticinfo import Table

def sha(data):
    return hashlib.sha256(data).hexdigest()

def table(name, dlc=False):
    folder = RETAIL / ('dlc/dlc_01' if dlc else '') / BIN
    stem = name + ('.dlc_01' if dlc else '') + '.staticinfo'
    files = tuple((folder/(stem+ext)).read_bytes() for ext in ('header','body'))
    h,b,side = parser.named_to_legacy(*files)
    assert parser.named_from_legacy(h,b,side) == files
    return Table(b,h,2 if name=='storeinfo' else 4)

def package(variant):
    name,digest={
        'regular':('Alden_Shop_No_DLC_17.3.15.zip','adda8d786b5c25ecab8deae9e18b1bb194f6cfa07d8b0b8401a8fcf14b2eff48'),
        'dlc':('Alden_Shop_DLC_17.4.18.zip','8515a011118eef6445182a471596bc6edb3baa345e11aeaafb074580edade7f7')
    }[variant]
    path=args.previous/name
    assert sha(path.read_bytes())==digest
    with zipfile.ZipFile(path) as z:
        return {name:z.read(name) for name in z.namelist()}

def translated_names(keys):
    result={}
    for lang in ('kor','eng','jpn','rus','tur','spa-es','spa-mx','fre','ger',
                 'ita','pol','por-br','zho-tw','zho-cn','ara'):
        data=(LANGUAGES/lang/'item.paloc').read_bytes()
        names = {int(r['string_key']):r['string_value'] for r in parser.parse_paloc_bytes(data)}
        localized = {k:names[(k<<32)|0x70].strip() for k in keys}
        assert all(localized.values()) and lang not in result
        result[lang] = localized
        print(lang,len(set(localized.values())),localized[1002787],flush=True)
    assert len(result)==15
    return result

def offers(folder):
    source = (folder/'shop_data_generated.hpp').read_text()
    return [(int(i),int(key),dlc=='true') for i,key,dlc in
            re.findall(r'\{(\d+)u,(\d+)u,(true|false)\}',source)]

def gear_items(base,dlc):
    def select(t):
        return {r.key:r for r in t.by_key.values() if
                re.fullmatch(r'Item_(Stat|Skill)_AbyssGear_.*_LV3',r.name,re.I)}
    rows, expansion = select(base), select(dlc)
    assert len(rows)==41 and rows.keys()==expansion.keys()
    names = {row.name:row.key for row in base.by_key.values()}
    gear = {}
    for key, row in rows.items():
        header = struct.pack('<HII',1,key,0)
        def parse(record):
            item, = parser.parse_table('iteminfo',record.data,header)
            assert item['category_info']==2501 and item['item_type']==74
            assert item['item_name']['index']==(key<<32)|0x70
            level, = item['enchant_data_list']
            return item['price_list'], level['buy_price_list']
        prices = parse(row)
        assert prices==parse(expansion[key])
        fields = []
        for tier,group in enumerate(prices):
            assert [p['key'] for p in group]==[1,15]
            for slot,p in enumerate(group):
                assert p['price']['item_info_wrapper']==p['key']
                if tier and p['key']!=1:
                    continue  # Follow Alden's existing level I price policy.
                fields.append((key,p['key'],p['price']['price'],slot,bool(tier)))
        gear[names[row.name[:-1]+'1']] = (key,fields)
    assert len(gear)==len(rows)
    return gear

def dlc_weapons(base,dlc):
    # Explicit set of equippable DLC rewards for this build, excluding shields,
    # the temporary Test_OneHandSpeargun and Quest_Wood_Branch_01.
    chosen = (1004316,1004517,1005599,1006328,1006329,1006330,1005623,
              1005720,1006324,1006325,1006327,1004317,1004884,1006335,
              1006336,1006337,1004868,1004869,1005652,1006333,1006334,
              1005653,1006331,1006332,1004822)
    result={}
    for k in chosen:
        assert k not in base.by_key and k not in result
        row=dlc.by_key[k]
        item,=parser.parse_table('iteminfo',row.data,struct.pack('<HII',1,k,0))
        assert item['key']==k and item['item_name']['index']==(k<<32)|0x70
        assert item['category_info'] in (103,105,114,202,204,205,212,310)
        assert item['max_stack_count']==1 and item['item_icon_list'] and item['equip_type_info']
        levels=item['enchant_data_list']
        assert len(levels)==11
        fields=[]
        for tier,prices in enumerate((item['price_list'],levels[0]['buy_price_list'])):
            assert [p['key'] for p in prices] in ([1],[1,15])
            for slot,p in enumerate(prices):
                assert p['price']['item_info_wrapper']==p['key']
                if not tier or p['key']==1:
                    fields.append((k,p['key'],p['price']['price'],slot,bool(tier)))
        result[k]=fields
    return result
