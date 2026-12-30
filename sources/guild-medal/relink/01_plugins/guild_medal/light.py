"""Optical falloff around the two skinned Iceborne streams in GU's model pass."""
import struct
import numpy as np
from mrl import apply_native_material
from texwrite import encode_tex

# Stock AppShaderPackage.mfx (53.36) state IDs, also used by the GU mesh pass.
# Accumulate RGB with source alpha, leave destination alpha alone. Depth-test
# against the scene and the hunter without punching a hole in the second strand.
ADD_ALPHA = 0xd3b1d18e  # BSAddAlpha
TEST_ONLY = 0x7d2f61bb  # DSZTest


def illuminated(mat, name, slot):
    raw = bytearray(apply_native_material(mat, name, slot, 'blend', unlit=True))
    at = struct.unpack_from('<I', raw, 24)[0] + 60 * slot
    assert struct.unpack_from('<2I', raw, at + 12) == (0x23baf188, 0xb81391b9)
    struct.pack_into('<2I', raw, at + 12, ADD_ALPHA if slot==2 else 0x23baf188, TEST_ONLY)
    return bytes(raw)


def stream_tex(albedo, bm, xm, mask):
    """Follow the two original UV islands from the crystal towards the tips."""
    h, w = mask.shape
    u, v = np.meshgrid(np.arange(w) / w, 1 - np.arange(h) / h)
    t = np.clip(np.where(u > .433, (.836 - v) * .53, 1 - v * .56), 0., 1.)
    white = np.clip((bm.min(2) - .825) * 8., 0, 1)
    grain = np.clip((bm[:, :, 0] + bm[:, :, 1] + bm[:, :, 2] - 2.37) * 2., -.2, .4)
    fade = np.clip((1 - t) / .17, .0, 1.) ** .6
    edge = np.clip((t - .28) / .64, 0, 1)
    color = np.stack([.36 - .045 * edge, .75 - .39 * edge, np.ones_like(edge)], axis=-1)
    color += (.19 * white + .12 * grain)[:, :, None]
    fleck = np.mod(52.982 * np.mod(.06711056 * u * w + .00583715 * v * h, 1.), 1.) - .5
    # Fall off across both UV islands. Preserve the source glints even where
    # the lit membrane itself becomes almost transparent.
    radius = np.where(u > .433, np.abs(u - .521) / .102, np.abs(u - .217) / .207)
    middle = np.exp(-2.65 * radius * radius)
    # The bead emits a thin, stippled thread. It only opens into a bright
    # band past the first bend, even when both strands initially coincide.
    opening = np.clip((t - .04) / .26, 0., 1.)
    opening = .41 + .59 * opening ** 2 * (3. - 2. * opening)
    amp = ((.046 + .14 * middle + .034 * xm) * opening + .29 * white + .13 * grain + .35 * fleck) * fade
    albedo[mask, :3] = np.clip(color[mask] * 255, 0, 255)
    albedo[mask, 3] = np.clip(amp[mask] * 255, 0, 255)
    # The small faceted crystal sits on the third rigid component of the MOD3.
    jewel = (u > .696) & (u < .986) & (v < .296)
    latitude = np.clip((v[jewel] - .008) / .283, 0., 1.)
    polar = 1 - latitude
    # Preserve the dark cap pattern. Iceborne's blue refraction is baked
    # into the original orb UVs, with a cold highlight at the light outlet.
    glass = albedo[jewel, :3].astype(float) * [.42, .67, .96]
    glass *= (.43 + .57 * np.clip(polar[:, None] * 4, 0., 1.))
    glass += np.exp(-((polar[:, None] - .76) / .17) ** 2) * [42, 75, 37]
    albedo[jewel, :3] = np.clip(glass, 0, 255)
    thread = (u > .643) & (v > .296) & (bm[:, :, 2] > bm[:, :, 0] * 1.65)
    albedo[thread, :3] = albedo[thread, :3].astype(float) * [.75, .74, .48]


# Screen-facing, skinned light profiles share the actual 3D centerline of
# each World mesh. No particles are spawned. All of the light is a single
# submesh. Consecutive samples can overlap without a bend folding a triangle.
CHAINS = ((3, *range(4, 17)), (3, *range(17, 30)))
RADIUS = 38.
SAMPLES = 100
CELL = 128
BINS = 32


def span(s):
    return np.interp(s, [0, .035, .2, .47, .73, .87, .97, 1],
                     [.26, .32, .65, 1.02, 1.33, 1.29, .93, .58])


# The top-right 256 x 256 pixels (plus a mip gutter) are unused by all
# five source meshes. Keep the haze in the second texture, tint the scene
# through this extra optical depth in the main texture before adding light.
DYE_X, DYE_Y, DYE_CELL = 736, 32, 64


def dye_atlas(albedo):
    assert albedo.shape == (1024, 1024, 4)
    # Clear a border around the tiles. Minification of adjacent opaque BM
    # pixels would otherwise pick up the four borders of the outer quads.
    albedo[DYE_Y-24:DYE_Y+4*DYE_CELL+24, DYE_X-24:DYE_X+4*DYE_CELL+24] = 0
    axis = ((np.arange(DYE_CELL) + .5) / DYE_CELL * 2 - 1) * RADIUS
    x, y = np.meshgrid(axis, axis)
    d = np.hypot(x, y)
    for k in range(16):
        s = (k + .5) / 16
        tip = np.clip((s - .38) / .55, 0, 1)
        opening = np.clip((s - .06) / .235, 0., 1.)
        fade = (.04 + .96 * opening ** 2 * (3. - 2. * opening)) * np.clip((1.-s)/.17,0,1)
        spacing = 306. * 1.31 / (1.12 * SAMPLES * span(s))
        sigma = 7.2
        tau = .59 * spacing / (np.sqrt(2 * np.pi) * sigma)
        opacity = 1. - np.exp(-tau * fade * np.exp(-.5 * (d / sigma) ** 2))
        u, v = DYE_X + k % 4 * DYE_CELL, DYE_Y + k // 4 * DYE_CELL
        patch = albedo[v:v+DYE_CELL, u:u+DYE_CELL]
        patch[:,:,:3] = [53 + 10 * tip, 136 - 50 * tip, 223]
        patch[:,:,3] = np.clip(opacity * 255 + .5, 0, 255)


def falloff_texture():
    """A cross-section is the integral of overlapping Gaussians along the
    projected stream. Normalize by sample spacing and the current width."""
    axis = ((np.arange(CELL) + .5) / CELL * 2 - 1) * RADIUS
    x, y = np.meshgrid(axis, axis)
    d = np.hypot(x, y)
    tex = np.zeros((CELL * 4, CELL * 8, 4), dtype=np.uint8)
    for k in range(BINS):
        s = (k + .5) / BINS
        tip = np.clip((s - .30) / .62, 0, 1)
        opening = np.clip((s - .042) / .24, 0., 1.)
        fade = np.clip((1. - s) / .16, 0, 1) ** .77 * np.clip(s / .075, 0, 1)
        fade *= .28 + .72 * opening ** 2 * (3. - 2. * opening)
        spacing = 306. * 1.31 / (1.12 * SAMPLES * span(s))
        def kernel(sigma):
            return spacing / (np.sqrt(2 * np.pi) * sigma) * np.exp(-.5 * (d / sigma) ** 2)
        core = (.159 + .052 * np.exp(-((s-.682)/.20)**2)) * kernel(5.7)
        veil = .155 * kernel(10.1)
        haze = .124 * kernel(15.8)
        energy = core + veil + haze
        r = (core * .81 + veil * .42 + haze * .145) / energy.clip(1.e-9)
        g = (core + veil * .78 + haze * .42) / energy.clip(1.e-9)
        alpha = energy * fade * (1 - .095 * tip) * (1 + .066 * np.sin(9 * s))
        alpha *= np.clip((RADIUS - d) * .15, 0., 1.)
        pixels = np.stack([r - .022 * tip, g - .259 * tip, np.ones_like(g), alpha], axis=-1)
        a, b = (k // 8) * CELL, (k % 8) * CELL
        tex[a:a+CELL, b:b+CELL] = np.clip(pixels * 255 + .5, 0, 255)
    return encode_tex(tex[:, :, [2, 1, 0, 3]], fmt='RGBA8', mip_count=4)


def light_rig(bones, streams):
    """Smoothly interpolate 14 live transforms per strand using quadratic
    B-splines. The extra joints share an identity bind to avoid radial drift."""
    mesh = dict(positions=[], normals=[], bone_indices=[], weights=[], uv=[], triangles=[], material_index=0)
    dye_uv = []
    rest = [np.zeros(3)]
    for b in bones[1:]:
        rest.append(rest[b[1]] + np.asarray(b[5:8]))
    for stream, spine in zip(streams, CHAINS, strict=True):
        first = len(bones)
        for _ in spine:
            bones.append((len(bones), 0, 255, 0, 0, 0., 0., 0.))
        knots = np.array([-rest[i][2] for i in spine])
        far = -np.min(np.asarray(stream['positions'])[:, 2]) + 2.5
        for i in range(SAMPLES):
            t = (i + .5) / SAMPLES
            f = np.interp(34.8 + t * (far - 34.8), knots, np.arange(len(knots)))
            j = int(f + .5)
            h = f - j
            if 0 < j < len(knots) - 1:
                ids = [first + j - 1, first + j, first + j + 1]
                weights = [.5*(.5-h)**2, .75-h*h, .5*(.5+h)**2]
            else:
                j = min(int(f), len(knots) - 2)
                ids, weights = [first+j, first+j+1], [1+j-f, f-j]
            k = min(int(t*BINS), BINS-1)
            size = RADIUS * span(t)
            a = len(mesh['positions'])
            for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
                mesh['positions'].append(((2*u - 1) * size, (2*v - 1) * size, 0.))
                mesh['normals'].append((0, 0, 1))
                mesh['bone_indices'].append(ids)
                mesh['weights'].append(weights)
                mesh['uv'].append(((k % 8 + u) / 8, 1 - (k // 8 + v) / 4))
                h = k // 2
                dye_uv.append(((DYE_X + h % 4*DYE_CELL + 1 + u*(DYE_CELL-2)) / 1024,
                               1 - (DYE_Y + h // 4*DYE_CELL + 1 + v*(DYE_CELL-2)) / 1024))
            b, c, d = a+1, a+2, a+3
            mesh['triangles'].extend([[a,b,c],[a,c,d],[a,c,b],[a,d,c]])
    assert len(bones) == 58
    return dict(mesh, uv=dye_uv, material_index=2), mesh
