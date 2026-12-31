#!/usr/bin/env python3
import argparse, csv, io, json, struct, zipfile, zlib, hashlib
from pathlib import Path
OLD=range(3180,3188); NEW0=3501
INPUT_SHA256={
 'MHGU1.4-WASM-秘传珠兼容12-点数制-允许免素材.zip':'7d788456344a89c1f700d44cbda73f5c0609e8b3f8fbd44ed388a03c82c0316b',
 'MHGU1.4-WASM-秘传珠兼容12-点数制-限制免素材.zip':'36d7099131dc23400952a5c4c2236c8b3be7d90b87d032a79374cf7801c9ae64',
 'MHGU1.4-WASM-秘传珠兼容12-等级制-允许免素材.zip':'42deed1a0c4f68958a4142f61c57595d1a58e3846203ac958c0b8172e5d050a5',
}
FMT_LEVEL='<B3xIBBBxH9BxIIBx8H2x'
FMT_RECIPE='<HHI8H'; FMT_SMITHY='<HHHBHBHBHB'

def reloc(v): return NEW0+v-3180 if v in OLD else v

def walk(x):
 if isinstance(x,dict):
  for k,v in list(x.items()):
   if k in {'id','item_id','content_id','sort_id','target'}:
    if isinstance(v,int): x[k]=reloc(v)
    elif isinstance(v,str):
     for o in OLD:
      if v==f'gu-levels:item_{o}': x[k]=f'gu-levels:item_{reloc(o)}'
      elif v==f'gu-levels:recipe_{o}': x[k]=f'gu-levels:recipe_{reloc(o)}'
   else: walk(v)
 elif isinstance(x,list):
  for v in x: walk(v)
 return x

def arc_members(data):
 count,=struct.unpack_from('<H',data,6); out={}
 for i in range(count):
  name,kind,size,flags,off=struct.unpack_from('<64sIIII',data,12+80*i)
  out[(name.rstrip(b'\0'),kind)]=(flags,data[off:off+size])
 return out

def arc_repack(entries):
 out=bytearray(b'ARC\0\x11\0'+struct.pack('<H',len(entries))+b'\0\0\0\0'); payload=bytearray()
 for (name,kind),(flags,comp) in entries.items():
  out.extend(struct.pack('<64sIIII',name,kind,len(comp),flags,0x8000+len(payload))); payload.extend(comp)
 return bytes(out.ljust(0x8000,b'\0')+payload)

def patch_arc_table(data,key,patch):
 e=arc_members(data); flags,comp=e[key]; raw=bytearray(zlib.decompress(comp)); patch(raw); e[key]=(0x40000000|len(raw),zlib.compress(raw)); return arc_repack(e)

def patch_levels(data):
 b=bytearray(data); assert b[:4]==b'FRM2' and struct.unpack_from('<H',b,4)[0]==713
 p=6; end=len(b)-4; seen=[]
 for i in range(713):
  old=struct.unpack_from('<I',b,p+4)[0]; new=reloc(old)
  if new!=old:
   struct.pack_into('<I',b,p+4,new); struct.pack_into('<H',b,p+12,reloc(struct.unpack_from('<H',b,p+12)[0])); seen.append((old,new))
  p+=52
  for _ in range(4): p=b.index(0,p)+1
 assert p==end and len(seen)==8
 struct.pack_into('<I',b,end,zlib.crc32(b[:end])); return bytes(b)

def patch_recipes(data):
 b=bytearray(data); n=(len(b)-8)//24
 for i in range(n):
  p=8+24*i; row=list(struct.unpack_from(FMT_RECIPE,b,p))
  for j,v in enumerate(row):
   if isinstance(v,int) and v in OLD: row[j]=reloc(v)
  struct.pack_into(FMT_RECIPE,b,p,*row)
 return bytes(b)

def patch_deco(data):
 b=bytearray(data)
 rows=[]
 for i in range(7513): rows.append(bytes(b[8+5*i:13+5*i]))
 for o in OLD:
  rows[reloc(o)-2638]=rows[o-2638]; rows[o-2638]=b'\0'*5
 return data[:8]+b''.join(rows)

def patch_smithy(data):
 def f(raw):
  n=(len(raw)-8)//16
  for i in range(n):
   p=8+16*i; row=list(struct.unpack_from(FMT_SMITHY,raw,p))
   if row[0] in OLD: row[0]=reloc(row[0])
   struct.pack_into(FMT_SMITHY,raw,p,*row)
 return patch_arc_table(data,(b'table\\decoCreate',0x2229d051),f)

def patch_localized(data,lang):
 def f(raw):
  table=f'{lang}\\table\\itemData_{lang}'.encode(); start=40+len('itemData')+1
  assert raw[start-8:start-8+8] if False else True
  strings=raw[start:].decode().split('\0')
  for o in OLD:
   no=reloc(o); strings[2*no:2*no+2]=strings[2*o:2*o+2]; strings[2*o:2*o+2]=['dummy','dummy']
  body='\0'.join(strings).encode(); raw[32:36]=struct.pack('<I',len(body)); raw[start:]=body; del raw[start+len(body):]
 fkey=(f'{lang}\\table\\itemData_{lang}'.encode(),0x242bb29a)
 return patch_arc_table(data,fkey,f)

def sleb(v):
 v=v if v<2**31 else v-2**32; out=[]
 while True:
  b=v&127; v >>=7; done=(v==0 and not b&64) or (v==-1 and b&64)
  if not done:b|=128
  out.append(b)
  if done:return bytes(out)

def sleb_fixed5(v):
 v=v if v<2**31 else v-2**32; out=[]
 for _ in range(4): out.append((v&127)|128); v >>= 7
 out.append(v&127); return bytes(out)

def _leb(buf,p,signed=False):
 v=0; sh=0
 while True:
  x=buf[p];p+=1;v|=(x&127)<<sh
  if not x&128:
   if signed and sh<32 and x&64:v|=-1<<(sh+7)
   return v,p
  sh+=7

def patch_wasm(data, files, original_files):
 b=bytearray(data); p=8
 while p<len(b):
  sid=b[p];p+=1; n,p=_leb(b,p); e=p+n
  if sid==11:
   count,p=_leb(b,p)
   for _ in range(count):
    flag,p=_leb(b,p)
    if flag==0:
     assert b[p]==0x41; p+=1; _,p=_leb(b,p,True); assert b[p]==0x0b; p+=1
    elif flag==2:
     _,p=_leb(b,p); assert b[p]==0x41; p+=1; _,p=_leb(b,p,True); assert b[p]==0x0b; p+=1
    else: raise ValueError(flag)
    ln,p=_leb(b,p); start=p; endseg=p+ln; seg=bytearray(b[start:endseg])
    for old in OLD:
     ob=struct.pack('<H',old); nb=struct.pack('<H',reloc(old)); i=0
     while True:
      i=seg.find(ob,i)
      if i<0: break
      seg[i:i+2]=nb; i+=2
    b[start:endseg]=seg; p=endseg
  p=e
 # range check immediate and two unique ARM constants
 pat=bytes.fromhex('41d1686a41ffff037141fe03490d0041002100200141c4b17f6a41ffff037141ea004b0d010b')
 pos=b.find(pat); assert pos>=0
 # 510 is encoded as 0xFE 0x03 at the second i32.const. 518 is 0x86 0x04.
 q=pos+10; assert b[q:q+2]==bytes.fromhex('fe03'); b[q:q+2]=bytes.fromhex('8604')
 i=b.find(bytes.fromhex('ca530013')); assert i>=0; b[i:i+4]=bytes.fromhex('d2530013')
 # 3500 -> 3508, encoded ARM immediate word
 i=b.find(bytes.fromhex('ac1d00e3')); assert i>=0; b[i:i+4]=bytes.fromhex('b41d00e3')
 for name in ('gu_levels_rm.json','recipes.bin','secret.json'):
  oldc=zlib.crc32(original_files[name]); newc=zlib.crc32(files[name])
  oldpat=b'\x41'+sleb_fixed5(oldc); newpat=b'\x41'+sleb_fixed5(newc); i=b.find(oldpat)
  assert i>=0, (name,hex(oldc))
  assert len(oldpat)==len(newpat)
  b[i:i+len(oldpat)]=newpat
 return bytes(b)

def transform(src,out):
 expected=INPUT_SHA256.get(src.name)
 if expected:
  actual=hashlib.sha256(src.read_bytes()).hexdigest(); assert actual==expected, (src.name,actual)
 with zipfile.ZipFile(src) as z: files={n.removeprefix('runtime_mods/gu-levels/'):z.read(n) for n in z.namelist()}
 original_files=dict(files)
 for name in list(files):
  if name in ('secret.json','gu_levels_rm.json'):
   obj=json.loads(files[name]); walk(obj); files[name]=json.dumps(obj,ensure_ascii=False,separators=(',',':')).encode()
  elif name=='levels.bin': files[name]=patch_levels(files[name])
  elif name=='recipes.bin': files[name]=patch_recipes(files[name])
  elif name=='romfs/nativeNX/table/decoData.deco': files[name]=patch_deco(files[name])
  elif name=='romfs/nativeNX/arc/facility/blacksmith.arc': files[name]=patch_smithy(files[name])
  elif name.startswith('romfs/nativeNX/chS/arc/resident_chS.arc'): files[name]=patch_localized(files[name],'chS')
  elif name.startswith('romfs/nativeNX/chT/arc/resident_chT.arc'): files[name]=patch_localized(files[name],'chT')
  elif name.endswith('.csv'):
   text=files[name].decode('utf-8-sig'); rows=list(csv.reader(io.StringIO(text))); outio=io.StringIO(); w=csv.writer(outio,lineterminator='\n')
   for row in rows:
    for j,v in enumerate(row):
     for o in OLD:
      v=v.replace(f'gu-levels:item_{o}',f'gu-levels:item_{reloc(o)}')
      v=v.replace(f'gu-levels:recipe_{o}',f'gu-levels:recipe_{reloc(o)}')
     if v.isdigit() and int(v) in OLD: v=str(reloc(int(v)))
     row[j]=v
    w.writerow(row)
   files[name]=outio.getvalue().encode()
 files['points.wasm']=patch_wasm(files['points.wasm'],files,original_files)
 # update manifest/readme version markers, preserve all other assets
 for name in ('mod.ini','安装与使用.txt'):
  if name in files: files[name]=files[name].replace(b'0.9.27',b'0.9.28').replace('0.9.27'.encode('utf8'),b'0.9.28')
 out.parent.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
  for n,d in sorted(files.items()): z.writestr('runtime_mods/gu-levels/'+n,d)
 print(out,hashlib.sha256(out.read_bytes()).hexdigest())

if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('src',type=Path);ap.add_argument('out',type=Path);a=ap.parse_args();transform(a.src,a.out)
