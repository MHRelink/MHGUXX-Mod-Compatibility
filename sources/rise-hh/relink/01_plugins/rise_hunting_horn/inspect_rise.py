"""Offline lookup in the provided Sunbreak Switch 16.0.1 data. No Steam offsets."""
from pathlib import Path
import sys, struct, lz4.block, capstone
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'rise_hammer/原作采集'))
import switch_methods as sm
raw=sm.MAIN.read_bytes()
def segment(i):
    f,b,n=struct.unpack_from('<III',raw,16+i*16)
    packed=struct.unpack_from('<I',raw,96+i*4)[0]
    return b,lz4.block.decompress(raw[f:f+packed],uncompressed_size=n)
db,data=segment(2)
tab=memoryview(data)[data.index(sm.TDB71):]
ntypes,nmethods=struct.unpack_from('<II',tab,12)
types,impls,methods,method_impls=struct.unpack_from('<4Q',tab,0x60)
pool=struct.unpack_from('<Q',tab,0xd0)[0]
if (ntypes,nmethods)!=(244484,1504046):raise ValueError('switch TDB layout')
def name(offset):
    return bytes(tab[pool+offset:pool+offset+192]).split(b'\0',1)[0].decode('utf8')
def find(keyword='Horn'):
    for t in range(1,ntypes):
        row=types+72*t
        ids,links=struct.unpack_from('<2Q',tab,row)
        desc=impls+((links>>38)&0x3ffff)*48
        s,ns=struct.unpack_from('<II',tab,desc)
        cls=name(s)
        if keyword not in cls:continue
        full=name(ns)+'.'+cls
        first=(struct.unpack_from('<Q',tab,row+32)[0]>>22)&0x3fffff
        count=struct.unpack_from('<H',tab,desc+24)[0]
        yield t,full,first,count
def method(m):
    owner,impl=struct.unpack_from('<II',tab,methods+12*m)
    return name(struct.unpack_from('<I',tab,method_impls+12*(impl&0x7ffff)+8)[0])
def show(a,count):
    for m in range(a,a+count):print(m,method(m))
def enums(t):
    fields,field_impls=struct.unpack_from('<2Q',tab,0x80)
    defaults=struct.unpack_from('<Q',tab,0xb8)[0]
    values=struct.unpack_from('<Q',tab,0xd8)[0]
    first=struct.unpack_from('<Q',tab,types+t*72+32)[0]>>44
    for ordinal in range(500):
        word=struct.unpack_from('<Q',tab,fields+8*(first+1+ordinal))[0]
        if word&0x7ffff!=t:return
        idx=(word>>19)&0x3ffff
        flags,bits,label=struct.unpack_from('<3I',tab,field_impls+12*idx)
        default=(bits>>26)|((label>>28)<<6)
        v=struct.unpack_from('<i',tab,values+struct.unpack_from('<I',tab,defaults+4*default)[0])[0]
        yield v,name(label&0xffffff)
text=None
def dump(a,n=160,s=None):
    global text
    if not text:text=segment(0)[1]
    md=capstone.Cs(capstone.CS_ARCH_ARM64,capstone.CS_MODE_ARM)
    for pos,_,op,arg in md.disasm_lite(text[a:a+n],a):
        line='%x %s %s'%(pos,op,arg)
        if s is None or s(line): print(line)
def funcs(ids):
    # Horn is in the secondary 56-byte registration block next to PlayerBase.
    if struct.unpack_from('<4I',data,0xd8d2348-db)!=(104100,2600,210,47):raise ValueError('Horn registration')
    if struct.unpack_from('<4I',data,0xd8cb690-db)!=(171157,688,209,47):raise ValueError('HornShell020 registration')
    sm.SECONDARY[104100]=0xd8d2340
    sm.SECONDARY[171157]=0xd8cb688
    return {x[4]:int(x[-1],16) for x in sm.resolve(indices=ids)}
