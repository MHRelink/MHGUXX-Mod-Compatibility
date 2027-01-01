"""Check actual GU skinning at the tail joint, including frames outside combat."""
from collections import defaultdict
from hashlib import sha256
from math import dist
from pathlib import Path
from struct import unpack_from
import json
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from assets import q, u32
from birds import BIRDS, NX, OUT
from poses import channels


def matrix(raw, offset):
    a = unpack_from('<16f', raw, offset)
    assert a[3::4] == (0., 0., 0., 1.)
    return tuple(a[i::4] for i in range(3))


def multiply(a, b):
    x, y, z = b
    return tuple((i*x[0]+j*y[0]+k*z[0], i*x[1]+j*y[1]+k*z[1],
                  i*x[2]+j*y[2]+k*z[2], i*x[3]+j*y[3]+k*z[3]+t)
                 for i,j,k,t in a)


def transform(m, p):
    x, y, z = p
    return tuple(i*x+j*y+k*z+t for i,j,k,t in m)


class Rig:
    def __init__(self, raw):
        base = u32(raw, 36)
        self.parent = [raw[base+24*i+1] for i in range(48)]
        self.local = [matrix(raw, base+24*48+64*i) for i in range(48)]
        self.inverse = [matrix(raw, base+88*48+64*i) for i in range(48)]

    def pose(self, tracks, frame, order=range(48)):
        def sample(j, use, default):
            keys = tracks.get((j,use))
            return default if keys is None else keys[0 if len(keys)==1 else frame]

        worlds = {}
        for j in order:
            loc = self.local[j]
            rotation = sample(j, 0, None)
            if rotation is not None:
                x,y,z,w = rotation
                s = 2/(x*x+y*y+z*z+w*w)
                r = ((1-s*(y*y+z*z), s*(x*y-z*w), s*(x*z+y*w)),
                     (s*(x*y+z*w), 1-s*(x*x+z*z), s*(y*z-x*w)),
                     (s*(x*z-y*w), s*(y*z+x*w), 1-s*(x*x+y*y)))
            else:
                r = loc
            a,b,c = sample(j, 2, (1.,1.,1.))[:3]
            t = sample(j, 1, None)
            local = tuple((row[0]*a, row[1]*b, row[2]*c, t[k] if t else loc[k][3])
                          for k,row in enumerate(r))
            parent = self.parent[j]
            worlds[j] = local if parent == 255 else multiply(worlds[parent], local)
        return {j:multiply(worlds[j], self.inverse[j]) for j in order}


def skin(raw, p):
    first = unpack_from('<H', raw, p+6)[0]/32767
    second, third = unpack_from('<2e', raw, p+24)
    weights = first, second, third, 1-first-second-third
    result = defaultdict(float)
    for joint, weight in zip(raw[p+16:p+20], weights):
        assert weight >= -1e-7
        if weight > 1e-8:
            result[joint] += weight
    return dict(result)


def vertices(raw, group):
    offsets = set()
    for i in range(unpack_from('<H', raw, 8)[0]):
        mesh = u32(raw, 48)+48*i
        if u32(raw, mesh+4)&4095 == group:
            count = unpack_from('<H', raw, mesh+2)[0]
            first = u32(raw, 52)+u32(raw, mesh+16)
            offsets.add(range(first, first+28*count, 28))
    span, = offsets
    return span


def validate(raw):
    assert raw[:6] == b'MOD\0\xd4\0'
    assert unpack_from('<3HI', raw, 6) == (48,23,23,5477)
    assert u32(raw, 60) == len(raw) == u32(raw, 56)+2*u32(raw, 16)
    assert u32(raw, 56) == u32(raw, 52)+u32(raw, 24)
    body, tip = vertices(raw, 0), vertices(raw, 1)
    body_pos = defaultdict(list)
    for p in body:
        body_pos[raw[p:p+6]].append(p)
    rim = {}
    assert len(tip) == 400
    origin = unpack_from('<3f', raw, 80)
    scale = max(hi-lo for lo,hi in zip(origin, unpack_from('<3f', raw, 96)))/32767
    def xyz(p):
        return tuple(a+scale*b for a,b in zip(origin, unpack_from('<3H',raw,p)))
    for idx, p in enumerate(tip):
        key = raw[p:p+6]
        weights = skin(raw, p)
        assert abs(sum(weights.values())-1)<1e-6
        if key in body_pos:
            assert len(body_pos[key]) == 2
            assert all(skin(raw, q) == weights == {42:1.} for q in body_pos[key])
            rim[idx] = body_pos[key][0]
        else:
            assert weights.keys() <= {43,44}
    assert len(rim) == 20 and len(set(rim.values())) == 10

    # Parse the draw directory, including the extra envelope on the sleeve.
    cursor = u32(raw, 48)+23*48
    assert cursor+144*u32(raw, 128) == u32(raw, 52)
    covered = set()
    for i in range(23):
        row = u32(raw, 48)+48*i
        count = raw[row+37]
        if u32(raw, row+4)&4095 == 1:
            first, n = unpack_from('<2I', raw, row+24)
            ids = set(unpack_from(f'<{n}H',raw,u32(raw,56)+first*2))-{65535}
            covered.update(ids)
            envelopes = {u32(raw, k): k for k in range(cursor, cursor+count*144, 144)}
            assert len(envelopes) == count
            assert set(envelopes) == {j for v in ids for j in skin(raw, tip[v])}
            for v in ids:
                for joint in skin(raw, tip[v]):
                    env = envelopes[joint]
                    lo = unpack_from('<3f', raw, env+32)
                    hi = unpack_from('<3f', raw, env+48)
                    # GU positions are quantized. The envelopes retain source precision.
                    assert all(a-.017 <= x <= b+.017 for a,x,b in zip(lo,xyz(tip[v]),hi))
        cursor += count*144
    assert covered == set(range(400)) and cursor == u32(raw, 52)
    assert all(unpack_from('<f', raw, u32(raw,36)+24*j+4)[0] > 0 for j in (42,43,44))
    return rim


def run():
    report = []
    for bird in BIRDS:
        arc = (NX/f'arc/enemy/{bird.tag}.arc').read_bytes()
        members = {k:fn() for _,k,_,__,fn in q.members(arc) if k in (0x58a15856,0x76820d81)}
        raw, lmt = members[0x58a15856], members[0x76820d81]
        rim = validate(raw)
        rig = Rig(raw)
        tip = vertices(raw, 1)
        def vertex(buf,p):
            xyz = tuple(x/32767 for x in unpack_from('<3H',buf,p))
            (bone,weight), = skin(buf,p).items()
            assert weight == 1
            return bone, xyz
        pairs = {(vertex(raw,body),vertex(raw,tip[idx])) for idx,body in rim.items()}
        assert len(pairs) == 10
        clips = frames = 0
        after = 0.
        for slot in range(200):
            offset = u32(lmt,8+slot*4)
            if not offset:
                continue
            n = u32(lmt,offset+8)
            tracks = channels(lmt,offset,n)
            assert all((j,0) in tracks for j in (40,41,42,44))
            assert not any(45 <= j <= 47 for j,_ in tracks)
            clips += 1
            frames += n
            for frame in range(n):
                pose = rig.pose(tracks, frame, (0,1,2,40,41,42,43,44))
                for (a,x),(b,y) in pairs:
                    shaft = transform(pose[a],x)
                    corrected = dist(shaft,transform(pose[b],y))
                    assert corrected < 1e-6, (bird.tag,slot,frame,corrected)
                    after = max(after,corrected)
        assert (clips,frames) == [(113,22525),(98,18928),(107,19796)][bird.variant]
        row = dict(tag=bird.tag, model=sha256(raw).hexdigest(), clips=clips, frames=frames,
                   rim_points=len(pairs), max_gap_after=after)
        print(row,flush=True)
        report.append(row)
    (OUT/'tail-alignment.json').write_bytes(json.dumps(report,indent=2).encode())


if __name__ == '__main__':
    run()
