"""Compile the local FZ action callbacks and emitter banks for the scene API."""
import math
from collections import defaultdict
from combat import HERE, read, u16, u32, coords, array_c, pack
from particle_mesh import MeshBank, LIMITS, SIDE

LAYER_HASH=['ccbbe81a650c794ab4a3981d9a6530118bcc11ef696099ee7ed00c50e4fc5a74', '1bd0d6ec087f73f5f729132235ffcfa038a0af699162b20ef4bff1613a61f33b', '4d2dfcb84f0b6610b890644d238955914aa5262b53a78d41f8061cd4afa22ba9', '8d3c7efcae175533937de58a982e672f9c2214306fe5c0bcaf1473c6e96a943e', '11cf6b1ab1eccd8bafd1d37e8a4429fd94268c3178a3b73fe35531da2749e55b', '1ee1543ed4ccc50af0f363760e290c088c36d51fa599dee7569692c311815c6b', 'dfbe81fc3f1760789c8211d0fc896bcec6b6de64e89b5597eb5490d3b36603fd']

# The low byte preserves motion flags. The upper bits distinguish the body
# parts spawned by the PC callbacks and the ground contact emitters.
FOLLOW, JOINT_BASIS, GROUND, WORLD = 8, 256, 512, 1024
MAX_LIFE = 900  # longest controller motion is 882 samples


def timeline(raw, moves):
    entries = []
    start = 12+4*u16(raw,2)
    for p in range(start,start+32*u16(raw,4),32):
        x,y,z,clip,frame,joint,sel,bank,flags = read('<3f6H',raw,p)
        clip -= 1000
        if clip not in moves:
            continue
        assert joint < 62 and 1170 <= bank <= 1173 and flags in (0,2,3,8,72,128)
        entries.append([clip,frame,joint,bank,sel,flags,[x,y,z],'layer7',0])
    assert len(entries) == 156

    def fx(clip, frame, joint, sel, bank=1170, flags=0, duration=0, offset=(0,0,0), origin='callback'):
        assert 0 <= frame <= moves[clip]
        entries.append([clip,frame,joint,bank,sel,flags,offset,origin,duration])

    # PC vtable + 0x70c + 4*clip. Shell 9 carries a bank/selector/joint
    # tuple and counts down at 30 Hz. In particular, the two shell-12
    # references in clip 148 are *different* from this attached blade.
    for clip,frame,joints,selector,ticks in [
            (134,200,[53],1,124), (138,80,[40,45],3,185),
            (139,100,[46],5,95), (140,100,[41],5,95),
            (141,80,[40,45],3,85), (142,50,[40,45],3,85),
            (148,160,[22],4,40), (151,90,[22],2,80), (168,160,[22],4,40)]:
        for joint in joints:
            fx(clip,frame,joint,selector,1172,FOLLOW|JOINT_BASIS,2*ticks,origin='shell 9')

    # Shell 1 repeats at the interval in +0x18 until its +0x98 timer
    # runs out. Charge streams follow the joint. Ground pools stay behind.
    def repeat(clip,frame,joints,selector,period,ticks,follow=True,bank=1170,offset=(0,0,0)):
        for t in range(0,2*ticks,2*period):
            if frame+t > moves[clip]:
                break
            for j in joints:
                fx(clip,frame+t,j,selector,bank,FOLLOW if follow else GROUND,
                   2*ticks-t if follow else 0,offset=offset,origin='shell 1')

    for clip,frame,joints,ticks in [
            (134,140,[53],70), (138,10,[40,45],45), (139,50,[46],30),
            (140,50,[41],30), (141,30,[45,40],30), (142,10,[40,45],40),
            (148,130,[22],55), (151,30,[22],60),
            (153,40,[20,21,22],60), (168,40,[22],75)]:
        repeat(clip,frame,joints,12,15,ticks)
    # Four shell-1 calls, including two distinct positions on the last
    # tail joint. Local negative Z follows the bend of the tail.
    for clip,frame,ticks in [(150,40,75),(156,2,44)]:
        for joint,dz in [(20,-100),(21,-100),(22,-50),(22,-250)]:
            repeat(clip,frame,[joint],12,15,ticks,offset=(0,0,dz))
    for clip,frame,joints,period,ticks,after,tail in [
            (139,390,[46],20,40,20,20), (140,390,[41],20,40,20,20),
            (141,370,[46,41],20,60,20,40), (142,270,[41,46],20,50,20,30),
            (153,280,[22],15,40,20,20), (155,136,[53],20,60,20,40),
            (156,320,[22],20,80,0,80), (158,126,[53],20,100,40,60),
            (168,468,[37],20,50,20,30)]:
        repeat(clip,frame,joints,15,period,ticks,False)
        repeat(clip,frame+after,joints,10,5,tail)
    repeat(134,330,[49],10,10,25,bank=1171)
    repeat(134,330,[53],15,10,15,bank=1171)
    for clip,fr in [(135,30),(164,90)]:
        repeat(clip,fr,[53],4,5,20)
        repeat(clip,fr,[53],5,5,30)
    fx(135,200,53,9)
    for clip,fr in [(136,90),(157,34)]:
        fx(clip,fr,53,14,1171)
    fx(137,172,255,11)
    for joint,frames in [(41,[152,156,160,170]),(46,[228,232,236,246,256])]:
        for fr in frames:
            fx(138,fr,joint,21,1171,GROUND)
    # Standard and Zenith 141 both emit mirrored wet streaks from
    # joints 46/41 during [170,200), then paired splashes at +/-300.
    for t in range(170,200,2):
        fx(141,t,46,26)
        fx(141,t,41,25)
    for t in range(190,220,10):
        for x in (-300,300):
            fx(141,t,255,21,1171,GROUND,offset=(x,0,500))
    fx(139,158,46,13,1170,GROUND)
    fx(140,158,41,13,1170,GROUND)
    for clip,fr,joint in [(144,60,2),(166,180,37),(167,580,37)]:
        fx(clip,fr,joint,11,1170,GROUND)
    # Both Zenith callbacks use the actor position with zero rotation.
    # Each pulse stays at that point as the dragon takes off or lands.
    for fr in range(50,211,20):
        fx(161,fr,255,2,1171,WORLD)
    for fr in range(350,511,20):
        fx(162,fr,255,11,1170,WORLD)
    for clip,fr,bank,sel in [(133,2,1170,14),(131,20,1170,0),(132,90,1173,11),(165,88,1173,4)]:
        fx(clip,fr,255,sel,bank,duration=moves[clip]-fr,origin='adapted')
    return sorted(entries,key=lambda x:(x[0],x[1]))


def sample(keys, t, default, loop=False, angular=False):
    if not keys:
        return default
    cycles = 0
    if loop and keys[-1][0] > 0:
        cycles,t = divmod(t,keys[-1][0])
    prev = keys[0]
    result = keys[-1][1]
    for stop,val in keys:
        if stop >= t:
            w = max(0.,(t-prev[0])/max(1,stop-prev[0]))
            result = [a+(b-a)*w for a,b in zip(prev[1],val)]
            break
        prev = stop,val
    if cycles and angular:
        # Interpolating 348 -> 0 would briefly reverse the spinning blade.
        result = [x+cycles*(b-a) for x,a,b in zip(result,keys[0][1],keys[-1][1])]
    return result


def tables(raw):
    pos = 28
    result = []
    for n,size in enumerate((112,24,16,16,56,140)):
        end = pos+u16(raw,2+n*2)*size
        result.append([raw[p:p+size] for p in range(pos,end,size)])
        pos = end
    assert pos == len(raw)
    return result


ZERO = (0.,)*3
ONE = (1.,)*3


class Bank:
    def __init__(self, raw, local_count=120):
        self.local_count=local_count
        rows,vec,col,integer,short,wide = tables(raw)
        self.emitters = defaultdict(list)
        for r in rows:
            ident = u16(r,76)
            if ident == 65535:
                continue
            broad = u32(r,84)&1
            for d in (wide if broad else short):
                if u16(d,4) == ident:
                    self.emitters[u16(r,80)].append((r,d,broad))
        self.vec,self.col,self.integer = (defaultdict(list) for _ in range(3))
        for table,data,offset,clock,value in [
                (self.vec,vec,18,12,lambda a:coords(a,0)),
                (self.col,col,6,0,lambda a:a[8:12]),
                (self.integer,integer,6,0,lambda a:u32(a,8))]:
            for a in data:
                table[u16(a,offset)].append((u32(a,clock),value(a),u16(a,clock+4)&1))

    def keys(self, r, d, wide, meshes):
        rate = read('<f',r,92)[0]
        rate = rate if rate >= .01 else 1.
        life = min(MAX_LIFE,max(1,math.ceil(u16(d,12)*rate)))
        def curve(table,key,default,angular=False):
            a = table.get(key) if key else None
            if not a:
                return lambda t:default
            values = [(time*rate,v) for time,v,_ in a]
            return lambda t:sample(values,t,default,a[0][2],angular)

        local = 0 if wide else u16(d,38)
        move = curve(self.vec,u16(d,14),ONE if wide else ZERO)
        angle = curve(self.vec,local or u16(d,16),ONE if wide else ZERO,not wide)
        size = curve(self.vec,u16(d,18),ONE)
        depth = curve(self.vec,0 if wide else u16(d,34),ZERO)
        color = curve(self.col,u16(d,110 if wide else 32),(255,)*4)
        mesh_keys = self.integer.get(u16(d,10),()) if u16(d,10) else ()
        mode = d[108 if wide else 22]
        periods = read('<2H',d,112) if wide else read('<2i',d,24)
        assert mode in (0,1,2,3,7)
        uv = curve(self.vec,periods[0],ZERO) if mode == 7 else lambda t:ZERO
        speed = [.5/(p*rate) if p and mode in (1,i+2) else 0 for i,p in enumerate(periods)]
        flags = u32(d,0)
        blend = d[107 if wide else 21]
        assert blend in (0,1,2) and u16(d,6) in (0,1)
        assert 1 <= u16(r,88) <= 64
        base = [coords(r,p) for p in (0,24,48)]
        spread = [coords(r,p) for p in (12,36,60)]
        if wide:
            velocities = [list(coords(d,p)) for p in (20,44,68)]
            ranges = [list(coords(d,p)) for p in (32,56,80)]
            gravity = read('<f',d,92)[0]
            current = [list(v) for v in base]
            total = [[0.]*3 for _ in range(3)]
        frames,drift = bytearray(),bytearray()
        sequence = []
        # One guard key for continuous interpolation on 60/120 Hz displays.
        # Mesh selectors are inclusive step keys at the preceding even tick.
        for t in range(0,life+2,2):
            raw = u16(d,8)
            if mesh_keys:
                end = int(mesh_keys[-1][0]*rate)
                tick = t % max(1,end) if mesh_keys[0][2] else min(t,end)
                # The guard key is sampled for interpolation only. Frontier
                # emits even samples strictly before life (17 -> last 16).
                # Never jump to an unexported odd mesh at that guard.
                if t>=life and not meshes.silver:
                    tick=min(tick,(life-1)&~1)
                raw = next(v for time,v,_ in mesh_keys if int(time*rate) >= tick)
            assert 0 <= raw < 32768
            number = raw if u16(d,6) == 1 and raw < self.local_count else 32768+raw
            if t < life and (not sequence or sequence[-1][1] != number):
                sequence.append([t,number])
            mesh = meshes.mesh(number)
            if wide:
                p,rot,scale = current
                drift.extend(pack('<9f',*total[0],*total[1],*total[2]))
            else:
                p = [x+y for x,y in zip(base[0],move(t))]
                rot = [x+(math.radians(y) if local else y) for x,y in zip(base[1],angle(t))]
                scale = [x*y for x,y in zip(base[2],size(t))]
            rgba = list(color(t))
            if meshes.silver and number == 83 and blend == 1:
                # Both faces of the rippled highlight accumulate through
                # each crest in Relink. Keep the underlying silver visible.
                rgba[3] *= .42
            if flags & 0x40:
                # The GU scene API doesn't expose a map dust palette. Both
                # arenas have pale ground; keep the original alpha curve.
                rgba[:3] = [187,201,205]
            if blend == 2:
                # Closest available substitute for reverse subtraction.
                rgba[:3] = [23,31,36]
            values = [*p,*rot,*scale,depth(t)[2],*(a+b*t for a,b in zip(uv(t),speed))]
            assert len(values) == 12 and all(math.isfinite(v) for v in values)
            frames.extend(pack('<12f4BH2x',*values,*(round(v) for v in rgba),mesh))
            if wide:
                for i,multiplier in enumerate((move(t),angle(t),size(t))):
                    for j,m in enumerate(multiplier):
                        current[i][j] += velocities[i][j]
                        total[i][j] += ranges[i][j]
                        if i == 2:
                            current[i][j] = max(0.,current[i][j])
                        if i == 0 and j == 1:
                            velocities[i][j] -= gravity
                        velocities[i][j] *= m
                        ranges[i][j] *= m
        if not wide:
            spread[2] = [y/x if x else 0 for x,y in zip(base[2],spread[2])]
        return life,frames,drift,sequence,spread,flags,blend

    def children(self, r, d, wide, life):
        if wide or not u16(d,36):
            return
        keys = self.integer[u16(d,36)]
        assert keys and read('<f',r,92)[0] in (0.,1.)
        period = keys[-1][0] if keys[0][2] else 0
        delay = u16(r,78)
        for t,child,_ in keys:
            if t < life and (not period or t < period):
                yield [delay+t,delay+life,period,child & ~0x8000,coords(r,0)]


def compile(q,arc,mod,out,data,verified):
    source = [verified(HERE/f'reference/layer-{i+1}.bin',h) for i,h in enumerate(LAYER_HASH)]
    assets = {(k,n.split('\\')[-1]):fn() for n,k,_,_,fn in q.members(arc)
              if n.startswith('effect\\') and k in (0x58a15856,0x2749c8a8,0x241f5deb)}
    banks = {1170+i:Bank(raw) for i,raw in enumerate(source[:4])}
    ev = data['effects'] = timeline(source[-1],data['moves'][1])
    needed = {(e[3],e[4]) for e in ev}
    for shots in data['shots']:
        for r in shots:
            pair = data['src'][r['shell']]['fx']
            if pair:
                needed.add(tuple(pair))
    # The two callbacks run every fifth PC tick alongside child keys in
    # the bank. The travelling pillar itself has a null FX table entry.
    dive,land = (tuple(data['src'][i]['fx']) for i in (104,105))
    assert (dive,land) == ((1171,4),(1171,14))
    assert tuple(data['src'][142]['fx']) == (1171,16)
    # Row 23 has no SDT fx pair. Its initializer 0x112114b0 issues
    # 1171:16 itself. The paired missiles use the 5-tick ground trail.
    assert data['src'][23]['fx'] is None
    needed.update([(1171,6),(1171,9),(1171,11),(1171,13),(1170,8),dive,land])
    meshes = MeshBank(assets)
    ids,report,linked,sequences,layers,children,routes,keys,drifts=compile_routes(banks,needed,meshes)
    data['particles'] = dict(hashes=LAYER_HASH,routes=report,children=linked,sequences=sequences,
                             meshes=list(meshes.meshes),textures=list(meshes.tiles),lod=LIMITS)
    payload = keys+drifts+meshes.vertices+meshes.indices
    assert len(payload) < 8*1024*1024
    q.emit(mod,'silver.rgba',meshes.atlas.tobytes())
    q.emit(mod,'silver.bin',payload)
    header = (f'#define KEYS {len(keys)//56}\n#define DRIFTS {len(drifts)//36}\n'
              f'#define VERTS {len(meshes.vertices)//24}\n#define INDICES {len(meshes.indices)//2}\n'
              f'#define ATLAS_SIDE {SIDE}\n#define LODS {len(LIMITS)}\n'
              f'#define FX_DIVE {ids[dive]}\n#define FX_LAND {ids[land]}\n'
              f'#define FX_TAIL {ids[1171,6]}\n'
              f'#define FX_POOL {ids[1170,8]}\n#define FX_SKIM {ids[1171,13]}\n'
              f'#define FX_POOL_RANGE {data["pool_range"]}\n'
              f'#define FX_SWEEP {ids[1171,9]}\n#define FX_COLUMN {ids[1171,11]}\n')
    def add(typ,name,values):
        nonlocal header
        header += 'static const '+typ+' '+name+'='+array_c(values)+';\n'
    add('Volley','volleys[]',[[v['frame'],v['joint'],v['speed'],v['targets']] for v in data['volleys']])
    add('Mesh','mesh[]',meshes.records)
    add('Layer','layers[]',layers)
    add('Child','children[]',children)
    add('Route','routes[]',routes)
    add('Effect','effects[]',[[c,t,j,ids[bank,sel],flags,duration,v] for c,t,j,bank,sel,flags,v,_,duration in ev])
    add('Cue','cues[]',[[m,f,k] for m,seq in data['audio'].items() for f,k in seq])
    add('Turn','turns[]',[[m,*v] for m,seq in data['turns'].items() for v in seq])
    shots = []
    for z,seq in enumerate(data['shots']):
        for r in seq:
            assert r['frame']<=data['moves'][z][r['clip']]
            pair = data['src'][r['shell']]['fx']
            if r['shell']==23:pair=(1171,16)
            fields = ('clip','frame','shell','joint','angle','row','life','delay','radius','offset','start','end','velocity')
            shots.append([z,*[r[k] for k in fields],ids[tuple(pair)] if pair else 0])
    add('Shot','shots[]',shots)
    add('float','sine[91]',[round(math.sin(math.radians(i)),8) for i in range(91)])
    (out/'events.h').write_text(header)
    print('Effects',len(ev),'events,',len(ids),'routes,',len(layers),'layers,',len(sequences),
          'mesh sequences,',len(children),'child events,',len(meshes.records),'models,',len(meshes.tiles),'textures')


def compile_routes(banks,needed,meshes):
    """Compile only referenced layers and recursively expand their child emitters."""
    keys,drifts = bytearray(),bytearray()
    key_index,drift_index = {},{}
    def intern(chunk, width, index, dest):
        value = bytes(chunk)
        assert value and len(value)%width == 0
        if value not in index:
            index[value] = len(dest)//width
            dest.extend(value)
        return index[value]

    ids,report,linked,sequences = {},{},{},{}
    layers,children,routes = [],[],[[0]*5]
    # Resolve nested selectors once. A child starts at its parent's world
    # position on *its own* tick, so it stays behind a passing projectile.
    while needed:
        ident = min(needed)
        needed.remove(ident)
        if ident in ids:
            continue
        bank,sel = ident
        ids[ident] = len(routes)
        b = banks[bank]
        start,sub,latest = len(layers),len(children),0
        name = f'{bank}:{sel}'
        catalog = report[name] = []
        for r,d,wide in b.emitters[sel]:
            life,frames,drift,sequence,spread,flags,blend = b.keys(r,d,wide,meshes)
            delay,copies = u16(r,78),u16(r,88)
            latest = max(latest,delay+life)
            key = intern(frames,56,key_index,keys)
            vel = 1+intern(drift,36,drift_index,drifts) if drift else 0
            number = sequence[0][1]
            # Layers sharing an emitter (especially surface and highlight)
            # must also share the per-copy random orientation.
            group = u16(r,76) + 256*delay + 65536*wide
            priority = meshes.layer_priority(bank,sel,number,len(sequence)>1,wide)
            layers.append([delay,life,key,vel,copies,flags,blend,int(bool(u32(r,84)&2)),group,priority,spread])
            if len(sequence)>1:
                sequences[len(layers)-1] = sequence
            catalog.append([number,delay,life,copies,blend,len(layers)-1])
            for when,until,period,child,offset in b.children(r,d,wide,life):
                needed.add((bank,child))
                linked.setdefault(name,[]).append([when,until,period,child,offset])
                children.append([when,until,period,(bank,child),offset])
        assert catalog, name
        routes.append([start,len(layers)-start,sub,len(children)-sub,latest])
    for child in children:
        child[3] = ids[child[3]]
        assert not routes[child[3]][3], 'nested child depth exceeds one'
    return ids,report,linked,sequences,layers,children,routes,keys,drifts
