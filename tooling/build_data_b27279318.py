"""Recreate a 2.07 Alden or Healthbar ZIP from locally owned inputs."""
import argparse
import base64
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import zipfile

HERE=Path(__file__).resolve().parent
BIN='0008/gamedata/binarystaticinfo__/bin/'

def sha(b):return hashlib.sha256(b).hexdigest()

def alden(args,recipe,files):
    import lz4.block
    from crimson_mod_tools.staticinfo import Table
    spec=importlib.util.spec_from_file_location('dmm_parser',args.parser)
    parser=importlib.util.module_from_spec(spec);spec.loader.exec_module(parser)
    def inputs(name):
        return ['files/'+BIN+name+'.staticinfo'+s for s in ('header','body')]
    header,body=inputs('storeinfo')
    h,b,_=parser.named_to_legacy(files.pop(header),files.pop(body))
    row=bytearray(Table(b,h,2).by_key[3101].data)
    for offset,before,after in recipe['stockChanges']:
        if row[offset]!=before:raise ValueError('Unexpected merchant record')
        row[offset]=after
    manifest=recipe['manifest']
    manifest['targets'][0]['intents'][0]['new']=base64.b64encode(row).decode()
    files.pop('manifest.json')
    files['Alden Shop.json']=(json.dumps(manifest,ensure_ascii=False,indent=2)+'\n').encode()
    header,body=inputs('localstringinfo')
    h,b,_=parser.named_to_legacy(files[header],files[body])
    additions=[r for r in parser.parse_table('localstringinfo',b,h) if r['key'] in recipe['labelKeys']]
    assert len(additions)==len(recipe['labelKeys'])
    h,b,side=parser.named_to_legacy(*[(args.current/n[6:]).read_bytes() for n in (header,body)])
    now=parser.parse_table('localstringinfo',b,h)
    assert not set(recipe['labelKeys']).intersection(r['key'] for r in now)
    out=bytearray(struct.pack('<H',len(now)+len(additions))+h[2:])
    labels=set()
    for r in additions:
        out.extend(struct.pack('<II',r['key'],len(b)))
        b+=parser.serialize_table('localstringinfo',[r]);labels.add(str(r['game_string']['index']))
    files[header],files[body]=parser.named_from_legacy(bytes(out),b,side)
    for name,previous in list(files.items()):
        if not name.endswith('.paloc'):continue
        clean=(args.current/name[6:]).read_bytes()
        base=parser.parse_paloc_bytes(clean)
        extra=[r for r in parser.parse_paloc_bytes(previous) if r['string_key'] in labels]
        assert len(extra)==len(labels) and not labels.intersection(r['string_key'] for r in base)
        raw=parser.serialize_paloc(base+extra);block=lz4.block.compress(raw,store_size=False)
        prefix=bytearray(clean[:512]);struct.pack_into('<II',prefix,9,len(block),len(raw))
        files[name]=bytes(prefix)+block
    files['Alden Category Tabs.asi']=args.asi.read_bytes()

def healthbar(args,recipe,files):
    markup,=[n for n in files if n.endswith('.html')]
    doc,=[n for n in files if n.endswith('tagview_game.uibinary')]
    clean=(args.current/markup[6:]).read_bytes()
    prior=(args.previous_game/markup[6:]).read_bytes()
    with tempfile.TemporaryDirectory() as tmp:
        paths=[Path(tmp)/n for n in ('mod.html','old.html','current.html')]
        for p,b in zip(paths,(files[markup],prior,clean)):p.write_bytes(b)
        files[markup]=subprocess.check_output(['git','merge-file','-p',*map(str,paths)])
    def style(html):
        css=re.search(rb'<style>(.*?)</style>',html,re.S)[1]
        return struct.pack('<I',len(css))+css
    retail=(args.current/doc[6:]).read_bytes()
    assert retail.count(style(clean))==1
    files[doc]=retail.replace(style(clean),style(files[markup]))
    for name in list(files):
        if name.startswith('files/0008/'):del files[name]
    files['Healthbar.json']=(json.dumps(recipe['manifest'],ensure_ascii=False,indent=2)+'\n').encode()
    files['Healthbar Visibility.asi']=args.asi.read_bytes()
    assert sha(files[markup]).encode() in files['Healthbar Visibility.asi']

def main():
    cli=argparse.ArgumentParser(description=__doc__)
    for name in ('recipe','current','previous','asi','output'):
        cli.add_argument('--'+name,type=Path,required=True)
    cli.add_argument('--parser',type=Path);cli.add_argument('--previous-game',type=Path)
    args=cli.parse_args();recipe=json.loads(args.recipe.read_text(encoding='utf8'))
    if sha(args.previous.read_bytes())!=recipe['previousSha256']:raise ValueError('Wrong previous archive')
    with zipfile.ZipFile(args.previous) as z:files={n:z.read(n) for n in z.namelist()}
    (alden if recipe['kind']=='alden' else healthbar)(args,recipe,files)
    files['README.txt']=recipe['readme'].encode()
    for n,b in files.items():
        if n.endswith('.asi'):continue # A local compiler may add a different timestamp.
        if sha(b)!=recipe['members'][n]:raise ValueError('Unexpected asset: '+n)
    assert files.keys()==recipe['members'].keys()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    with zipfile.ZipFile(args.output,'w') as z:
        for n,b in sorted(files.items()):
            z.writestr(zipfile.ZipInfo(n,tuple(recipe['date'])),b,compress_type=zipfile.ZIP_DEFLATED)

if __name__=='__main__':main()
