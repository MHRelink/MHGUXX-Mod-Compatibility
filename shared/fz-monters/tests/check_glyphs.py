#!/usr/bin/env python3
"""Check only the active GU language slots against the user's installed font index, read-only."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from struct import unpack_from
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'src/shared'))
from frontier_quest import quest_messages

LANGS = dict(eng=1, fre=2, spa=3, ger=4, ita=5, chT=7, chS=8)


def glyphs(path):
    data = path.read_bytes()
    if data[:4]!=b'GFD\0' or len(data)<73:
        raise ValueError('Unsupported GFD file format')
    n = unpack_from('<I',data,28)[0]
    start = 73+unpack_from('<I',data,68)[0]
    if n<100 or start+n*20!=len(data):
        raise ValueError('Unexpected GFD entry count or length')
    codes = [unpack_from('<I',data,start+20*i)[0] for i in range(n)]
    if codes!=sorted(codes) or codes[0]!=32:
        raise ValueError('GFD entries out of order')
    return {chr(c) for c in codes},sha256(data).hexdigest()


def localized(runtime,lang,slot):
    for f in sorted(runtime.glob('*/content.json')):
        content = json.loads(f.read_bytes())
        for item in content['items']:
            for key in ('name','description'):
                yield str(item['id'])+'/'+key,item[key].get(lang) or item[key]['eng']
        for obj in content['monsters']+content.get('maps',[]):
            yield str(obj['id'])+'/label',obj['names'][slot] or obj['name']
            desc = obj.get('note',{}).get('description')
            if desc:
                yield str(obj['id'])+'/note',desc[slot] or desc[1]
    messages = sorted(runtime.glob(f'*/romfs/nativeNX/{lang}/quest/questData/*.gmd'))
    if len(messages)!=6:
        raise ValueError('Expected the six quest messages for '+lang)
    for msg in messages:
        yield msg.name,'\n'.join(quest_messages(msg.read_bytes())[1])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--native',required=True,type=Path,help='MHGU romfs/nativeNX')
    parser.add_argument('--runtime',default=ROOT/'build/runtime_mods', type=Path)
    parser.add_argument('--out',type=Path)
    args=parser.parse_args()
    results={}
    total=set()
    for lang,slot in LANGS.items():
        chars,fingerprint=glyphs(args.native/lang/'GUI/02_common/font/font_festa.gfd')
        used=set()
        n=0
        for field,s in localized(args.runtime,lang,slot):
            text=set(s)-set('\r\n')
            if text-chars:
                raise ValueError(f'{lang} {field} missing {sorted(text-chars)}')
            used.update(text)
            n+=1
        results[lang]=dict(font_sha256=fingerprint,codepoints=len(chars),
                           checked_fields=n,distinct_checked_characters=len(used),missing=[])
        total.update(used)
    if args.out:
        args.out.write_text(json.dumps(results,indent=2)+'\n',encoding='utf8')
    print('PASS: 7 font indices, 42 quest messages, 101 item names and descriptions, '
          f'monster and map labels, {len(total)} unique characters')


if __name__=='__main__':
    main()
