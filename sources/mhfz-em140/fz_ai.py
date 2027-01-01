"""Reparse all 14 EMD choice tables and compile the reviewed SD/HD dispatcher export."""
from struct import unpack_from
import json
from build_support import ASSETS, int_keys

SD = '69b65205b1f23a6989395cd811c414d410fe43d7acd3c33a565e2c564ad184f4'
HD = '95c580195f4080d2e9582c8c9df36abeb280476e088b6366583c5f138da8f301'
EMD = '9b1ab68aa21d86b977cf052a5d1567ce30bdc6ee2084e7e3a940241d7c560577'


def word(b, p): return unpack_from('<I', b, p)[0]


def script(b,start,index):
    p=start
    def expect(*values):
        nonlocal p
        assert b[p:p+len(values)]==bytes(values),(index,hex(p),values)
        p+=len(values)
    forced={}
    if index in (481,482,483,485,486,487):
        expect(0x79,0,2,4,0x79,1,1,0x80,0,1,0x80,1,32,0x82,3)
        forced[1]=b[p];p+=1
        expect(0x80,255,0x79,1,2,0x82,3)
        forced[2]=b[p];p+=1
        expect(0x79,2)
        assert forced=={1:20,2:2}
    expect(0x83,0,4)
    rows=[]
    for band in range(1,6):
        expect(0x83,band,0x80,0)
        n=b[p];p+=1
        row=[]
        for k in range(1,n+1):
            expect(0x80,k)
            w=b[p];p+=1
            expect(0x82,3)
            i=b[p];p+=1
            assert 0<w<=32 and 0<i<26
            row.append([i,w])
        assert sum(w for i,w in row)==32
        rows.append(row)
        expect(0x80,255)
    expect(0x83,255)
    if index==481: expect(0x83,255)
    if forced: expect(0x79,3)
    expect(255,1)
    return dict(offset=hex(start),size=p-start,query4=forced,bands=rows)


def generate(out, verified):
    source = ASSETS/'shiginryu'
    b = verified(source/'mhfemd.bin', EMD)
    raw = verified(source/'ai.json', '0f7181dcb718c8b09c8f3e8dd3445998f09b7996f994502773758c4ba64019d3')
    data = json.loads(raw, object_hook=int_keys)
    assert data['sources'] == {'mhfo.dll':SD,'mhfo-hd.dll':HD,'mhfemd.bin':EMD}
    assert data['pairs'] == [[147,148],[149,150],[151,152],[480,484],[481,485],[482,486],[483,487]]
    macros, special, slots = data['macros'], data['blind'], data['slots']
    directory=word(b,0x24)
    assert directory==0x268c0 and unpack_from('<H',b,word(b,0)+16)[0]==505
    tables={i:script(b,word(b,directory+i*4),i) for pair in data['pairs'] for i in pair}
    assert len(tables)==14 and tables[147]['bands'][0]==[[4,10],[9,4],[10,7],[14,7],[16,4]]
    ray=word(b,word(b,12)+140*192+176)+(200+168)*40+20
    trace=unpack_from('<f',b,ray)[0]+1000
    assert trace==4000
    def expand(row): return [i for i,w in row for _ in range(w)]
    choices=[[[expand(row) for row in tables[i]['bands']] for i in pair] for pair in data['pairs']]
    assert all(len(row)==32 for pair in choices for table in pair for row in table)
    blind=[[c for g,i,w in row for c in [slots[i][0] if g==3 else 11]*w] for row in special]
    assert special[1][-1][:2]==[3,17] and blind[1][-1]==151
    compiled=[]
    for m in macros:
        compiled.append([slots[m['positive']][0],slots[m['negative']][0],m['turn'],m['min_angle'],
                         int(m['skip_query2']),int(m['backstep_query3'])] if 'positive' in m else [0]*6)
    def values(a): return json.dumps(a).replace('[','{').replace(']','}')
    # No GU rank is inferred from star count: bind the two existing quests explicitly.
    profiles=[0,6]
    hp=[row+[0]*(4-len(row)) for row in data['hp']]
    header=''.join('static const unsigned char '+name+'='+values(val)+';\n' for name,val in [
        ('profiles[2]',profiles),('choices[7][2][5][32]',choices),('hp_steps[7][4]',hp),('blind[2][32]',blind)])
    header+='static const unsigned short table_ids[7][2]='+values(data['pairs'])+';\n'
    header+=f'static const float trace_length={trace};\n'
    header+='static const float limits[4]='+values(data['limits'])+';\nstatic const Macro macros[26]='+values(compiled)+';\n'
    (out/'ai.h').write_text(header,encoding='ascii')
    assert data['tables'] == tables and data['trace'] == trace
    assert data['quests'] == {11914001+i:data['pairs'][profile] for i,profile in enumerate(profiles)}
    (out/'ai.json').write_bytes(raw)
    return data
