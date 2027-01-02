"""Build complete triangle lists at fixed costs for the WASM scene budget."""
import heapq
import math
import re
from struct import pack

from PIL import Image
from combat import coords, read, u16, u32

SIDE = 1024
# Coordinates and repeat counts in 128-pixel squares. The host can only
# clamp, so the scrolling material needs more than one copy in the atlas.
TILES = {
    't0': (0, 0, 4, 3), 't1': (4, 2, 2, 2), 't2': (0, 3, 4, 4),
    't3': (4, 0, 3, 2), 't32769': (6, 2, 2, 2), 't32771': (4, 4, 2, 2),
    't32773': (6, 4, 2, 2), 't32777': (7, 0, 1, 1),
}
# The first level never exceeds half of the host's 2048 triangles. The
# smaller levels are used for repeated sprays and overlapping eruptions.
LIMITS = (1024, 384, 160, 64, 24, 8, 4)


def untile(d):
    size = u32(d, 8)
    w, h = size >> 6 & 8191, size >> 19
    assert w == h and w in (64, 128, 256) and len(d) == 24 + w * h * 4
    out = bytearray(w * h * 4)
    height = min(h // 8, 16)
    for i in range(0, len(out), 16):
        y, x = divmod(i, w * 4)
        gob = (y // (8 * height) * (w // 16) + x // 64) * height + y // 8 % height
        addr = 24 + 512 * gob + (x // 32 % 2) * 256 + (y % 8 // 2) * 64 + (x // 16 % 2) * 32 + y % 2 * 16
        out[i:i+16] = d[addr:addr+16]
    return Image.frombytes('RGBA', (w, h), bytes(out))


def levels(vertices, triangles):
    """Collapse short edges with low plane error, keeping UV seams split.

    Positions shared by two strips collapse together. Select original
    endpoints so every LOD can use the same read-only vertex array.
    """
    if len(triangles) <= LIMITS[-1]:
        return [triangles] * len(LIMITS)

    groups = {}
    for i, v in enumerate(vertices):
        groups.setdefault(v[:3], []).append(i)
    points = list(groups)
    copies = list(groups.values())
    parent = list(range(len(points)))
    group = {v: j for j, ids in enumerate(copies) for v in ids}
    faces = [[group[x] for x in tri] for tri in triangles]
    links = [set() for _ in points]
    # Symmetric plane quadrics, packed upper triangle.
    quad = [[0.] * 10 for _ in points]
    edges = set()
    alive = 0
    for i, face in enumerate(faces):
        a, b, c = face
        if a == b or b == c or a == c:
            continue
        pa, pb, pc = points[a], points[b], points[c]
        x, y, z = (pb[j] - pa[j] for j in range(3))
        u, v, w = (pc[j] - pa[j] for j in range(3))
        n = (y*w-z*v, z*u-x*w, x*v-y*u)
        length = math.hypot(*n)
        if length < 1e-9:
            continue
        plane = [x/length for x in n] + [-sum(x*y for x, y in zip(n, pa))/length]
        q = [x*y for j,x in enumerate(plane) for y in plane[j:]]
        for j in face:
            links[j].add(i)
            quad[j] = [a+b for a,b in zip(quad[j], q)]
        for x,y in ((a,b), (b,c), (c,a)):
            edges.add((min(x,y), max(x,y)))
        alive += 1
    assert alive
    version = [0] * len(points)
    heap = []

    def cost(a, b):
        # Contract onto b. The small length term also orders planar edges.
        x,y,z = points[b]
        i,j,k = points[a]
        q = quad[a]
        error = x*(x*q[0]+2*(y*q[1]+z*q[2]+q[3])) + y*(y*q[4]+2*(z*q[5]+q[6])) + z*(z*q[7]+2*q[8])+q[9]
        return max(error, 0.) + .045*((x-i)**2+(y-j)**2+(z-k)**2)

    def add_edge(a,b):
        ca,cb = cost(a,b),cost(b,a)
        if ca > cb or (ca == cb and a > b):
            a,b = b,a
        heapq.heappush(heap, (min(ca,cb),a,b,version[a],version[b]))

    for a,b in edges:
        add_edge(a,b)

    def remap(index):
        root = group[index]
        while parent[root] != root:
            root = parent[root]
        options = copies[root]
        if len(options) == 1:
            return options[0]
        uv = vertices[index]
        return min(options, key=lambda k: (vertices[k][3]-uv[3])**2+(vertices[k][4]-uv[4])**2)

    result = []
    for limit in LIMITS:
        changed = False
        while alive > limit and heap:
            _,a,b,va,vb = heapq.heappop(heap)
            if version[a] != va or version[b] != vb or not links[a] or not links[b]:
                continue
            common = links[a] & links[b]
            if not common or alive <= len(common):
                continue
            parent[a] = b
            version[a] += 1
            version[b] += 1
            quad[b] = [x+y for x,y in zip(quad[b],quad[a])]
            for i in common:
                for k in faces[i]:
                    links[k].remove(i)
                alive -= 1
            for i in links[a]:
                face = faces[i]
                face[face.index(a)] = b
                links[b].add(i)
            links[a].clear()
            for k in {x for i in links[b] for x in faces[i] if x != b}:
                add_edge(k,b)
            changed = True
        if result and not changed:
            result.append(result[-1])
        else:
            ids = sorted({i for group_links in links for i in group_links})
            assert len(ids) == alive
            mapping = [remap(i) for i in range(len(vertices))]
            result.append([tuple(mapping[j] for j in triangles[i]) for i in ids])
    return result


def mist_grid(verts):
    """Retain the complete 5x5 smoke tile and its centre at all distances."""
    assert len(verts) == 25
    ids = sorted(range(25),key=lambda i:(-round(verts[i][1],3),verts[i][0]))
    assert all(abs(verts[i][2]-verts[0][2])<.001 for i in ids)
    faces = []
    for j in (0,10):
        for i in (0,2):
            a,b,c,d = (ids[j+i+k] for k in (0,10,2,12))
            faces.extend(((a,b,c),(c,b,d)))
    # The last-resort level keeps all corners, the UVs and the centre
    # even when a whole field of eruptions is inside the camera frustum.
    fan = [(ids[a],ids[b],ids[12]) for a,b in ((0,20),(20,24),(24,4),(4,0))]
    return [faces if limit >= 8 else fan for limit in LIMITS]


def pool_lods(verts, lods):
    """Preserve the outline and moving radial UV seam on m11 and m12.

    The two meshes share the same sixteen-sided pool but use different
    texture seams. Generic edge collapse flattens the rim at low budgets.
    Keep concentric rings from the actual mesh for the smaller LODs.
    """
    def ring(low,high):
        points = {v[:3]:v for v in verts if low <= math.hypot(v[0],v[2]) < high}
        assert len(points) == 16
        return sorted(points.values(),key=lambda v: math.atan2(v[2],v[0]))

    centre = min(verts,key=lambda v: math.hypot(v[0],v[2]))
    middle,rim = ring(400,455),ring(555,600)
    def add(v,u,alpha):
        # Unwrap one full wave from the centre to the rim within the
        # duplicated tile. Angular seams repeat four times around the pool.
        phase = v[4]+int(v is not centre)
        verts.append((*v[:3],u,phase,*v[5:8],alpha))
        return len(verts)-1

    for level,step in [(3,1),(4,1),(5,2),(6,4)]:
        tris = []
        for a in range(0,16,step):
            b = (a+step)%16
            u = ((-a)%4 or 4)*.25
            v = u-step*.25
            c = add(centre,(u+v)/2,255)
            x,y = add(rim[a],u,36),add(rim[b],v,36)
            if level == 3:
                m,n = add(middle[a],u,245),add(middle[b],v,245)
                tris.extend([(c,m,n),(m,x,n),(n,x,y)])
            else:
                tris.append((c,x,y))
        lods[level] = tris
    return lods


class MeshBank:
    silver = True
    tag = 'em074_02'
    def priority(self, bank, sel, number):
        return (bank==1172 and 1<=sel<=5) or number in (28,29,53,54,81,82,83,89)

    def layer_priority(self, bank, sel, number, animated, wide):
        if self.priority(bank, sel, number):
            return 0
        if number < 32768 and not animated and not wide:
            return 1
        return 2 if animated else 3

    def __init__(self, assets):
        self.assets = assets
        self.atlas = Image.new('RGBA', (SIDE, SIDE))
        self.tiles = {}
        self.meshes = {}
        self.records = []
        self.vertices = bytearray()
        self.indices = bytearray()
        # The quiet, radial warning used only by attacks without a matching
        # telegraph occupies its own padded square. It shares the depth pass.
        for y in range(128):
            for x in range(128):
                r2 = ((x-63.5)**2 + (y-63.5)**2) / 62**2
                self.atlas.putpixel((x,896+y), (255,255,255,round(255*max(0,1-r2)**2)))

    def texture(self, name):
        if name not in self.tiles:
            x,y,w,h = (n*128 for n in TILES[name])
            im = untile(self.assets[0x241f5deb,name])
            # Relink uploads UNORM and blends before GU post processing.
            # Convert color channels to linear, leaving coverage untouched.
            curve = [round(255*((i/255+.055)/1.055)**2.4) if i>10 else round(i/12.92) for i in range(256)]
            if name == 't0':
                # A metal surface also reflects ambient skylight. The scene
                # API has no environment map so lift the dark stripes here.
                curve = [round(32+.72*c) for c in curve]
            im = im.point(curve*3+list(range(256)))
            assert w % im.width == h % im.height == 0
            for yy in range(y, y+h, im.height):
                for xx in range(x, x+w, im.width):
                    self.atlas.paste(im, (xx,yy))
            self.tiles[name] = (x,y,im.width,w,h)
        return self.tiles[name]

    def mesh(self, number):
        if number in self.meshes:
            return self.meshes[number]
        name = f'm{number}'
        d = self.assets[0x58a15856,name]
        mat = self.assets[0x2749c8a8,name]
        tex = re.search(rb'effect\\frontier_'+self.tag.encode()+rb'\\(t\d+)\0',mat)[1].decode()
        xx,yy,side,width,height = self.texture(tex)
        nv,offset,index = u32(d,12),u32(d,52),u32(d,56)
        assert index-offset == 24*nv
        first = len(self.vertices)//24
        verts = [read('<3f4x2e4B',d,p) for p in range(offset,index,24)]
        strip,triangles = [],[]
        for p in range(index,index+2*u32(d,16),2):
            k = u16(d,p)
            if k == 65535:
                strip.clear()
                continue
            assert k < nv
            strip.append(k)
            if len(strip) >= 3:
                a,b,c = strip[-3:]
                if a != b and b != c and a != c:
                    triangles.append((a,b,c) if len(strip)%2 else (b,a,c))
        if number in (32845,32842):
            # A planar tile has zero plane error everywhere. Generic
            # contraction can throw away an outer corner or the centre.
            # Two subdivisions per axis keep the sprite's entire UV area.
            geometry = mist_grid(verts)
        else:
            geometry = levels(verts,triangles)
        if self.silver and number in (11,12):
            geometry = pool_lods(verts,geometry)
        # Relative indices let a bank contain more than 65,535 vertices
        # without doubling the size of every LOD list.
        assert len(verts) <= 65535
        # Floor once per mesh. Never wrap the individual vertices of a
        # triangle, including UVs across the end of a scrolling texture.
        origin = [min(v[j] for v in verts) for j in (3,4)]
        moving = tex in ('t0','t1','t3') if self.silver else True
        scale = side / SIDE
        for x,y,z,u,v,r,g,b,a in verts:
            us,vs = u-origin[0],v-origin[1]
            assert (us+(1 if moving else origin[0]))*side <= width
            assert (vs+(1 if moving else origin[1]))*side <= height
            # MOD particle RGB is linearized with 128 as neutral. The scene
            # API takes straight alpha, with no implicit vertex factor.
            def shade(c):
                return min(255,round(c*255/(255*1.001-c)))
            self.vertices.extend(pack('<5f4B',x,y,z,us*scale,vs*scale,shade(r),shade(g),shade(b),a))
        lods = []
        prev = None
        for limit,tris in zip(LIMITS,geometry):
            assert 0 < len(tris) <= limit
            if tris is not prev:
                start = len(self.indices)//2
                for tri in tris:
                    self.indices.extend(pack('<3H',*tri))
            lods.append([start,3*len(tris)])
            prev = tris
        centre = [(min(p)+max(p))*.5 for p in zip(*(v[:3] for v in verts))]
        radius = max(math.dist(centre,v[:3]) for v in verts)
        self.meshes[number] = len(self.records)
        self.records.append([first,len(verts),lods,centre,radius,[xx/SIDE,yy/SIDE],scale,origin,
                             [(xx+.5)/SIDE,(yy+.5)/SIDE],[(xx+width-.5)/SIDE,(yy+height-.5)/SIDE]])
        return self.meshes[number]
