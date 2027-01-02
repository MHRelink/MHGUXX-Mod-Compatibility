"""Import the six paired hunter clips from the reviewed, uncompressed em150 MOT.

Keep source slots and rig conventions local to this port. The controller sees
only GU logical joints. No attack or grip trigger is inferred from a slot ID.
"""
from bisect import bisect_right
from hashlib import sha256
from importlib.util import module_from_spec, spec_from_file_location
from math import cos, sin, tau
from os import getenv
from pathlib import Path
from struct import pack, unpack_from
from zlib import compress, decompress

MOT_SHA256 = '6a1f5dc9acbab849168f914a2b10d600d608b44d39e35270ad07d9fb877d6495'
# The two hunter rigs have an empty scene root, a carrier, then 19 body nodes.
# Logical joint 13 has no authored channel. Leave its normal GU pose intact.
BODY = (0, 14, 15, 16, 17, 18, 19, 1, 2, 5, 6, 7, 8, 9, 10, 11, 12, 3, 4)
LENGTHS = (79, 179, 113, 177, 11, 117)


def _source_block(data, slot):
    group, index = divmod(slot, 100)
    count, base = unpack_from('<II', data, 8 * group)
    if not (index < count and count == 100):
        raise ValueError(f'Missing MOT slot {slot}')
    start, = unpack_from('<I', data, (base & ~3) + 4 * index)
    length, = unpack_from('<I', data, start + 8)
    return data[start:start+length]


def extract(source):
    """Keep the paired authored curves only. No unrelated motions or actor data."""
    data = Path(source).read_bytes()
    if sha256(data).hexdigest() != MOT_SHA256:
        raise ValueError('Expected the reviewed em150 MOT directory')
    blocks = bytearray(b'TOA1')
    for i in range(190, 196):
        for slot in (i, i+200):
            block = _source_block(data, slot)
            blocks.extend(pack('<HI', slot, len(block)))
            blocks.extend(block)
    return compress(blocks, 9)


def _unpack(payload):
    data = decompress(payload)
    if not data.startswith(b'TOA1'):
        raise ValueError('Bad em150 curve directory')
    pos, layers = 4, {}
    for i in range(190, 196):
        for expected in (i, i+200):
            slot, size = unpack_from('<HI', data, pos)
            pos += 6
            block = data[pos:pos+size]
            if expected != slot or len(block) != size or size < 20 or unpack_from('<I', block, 8)[0] != size:
                raise ValueError(f'Bad em150 block at {expected}')
            layers[slot] = block
            pos += size
    if pos != len(data):
        raise ValueError('Trailing data after em150 curves')
    return layers


def _layer(data, slot, expected):
    kind, nodes, length, repeat, restart = unpack_from('<5I', data)
    if (kind, nodes) != (0x80000002, expected) or repeat not in (0, 1):
        raise ValueError(f'Unexpected MOT header {slot}')
    pos, curves = 20, []
    for node in range(nodes):
        _, n, size = unpack_from('<3I', data, pos)
        cursor, axes = pos + 12, {}
        for _ in range(n):
            tag, keys, span = unpack_from('<3I', data, cursor)
            mask = tag & 0x1ff
            axis = mask.bit_length() - 1
            if (not tag & 0x80000000 or (tag >> 16) & 255 != 0x12 or
                    not mask or mask != 1 << axis or axis in axes or
                    not keys or span != 12 + 8 * keys):
                raise ValueError(f'Unexpected MOT channel {slot}/{node}')
            values = [unpack_from('<4h', data, cursor + 12 + 8 * i) for i in range(keys)]
            if any(a[1] >= b[1] for a, b in zip(values, values[1:])):
                raise ValueError(f'Unordered MOT keys {slot}/{node}/{axis}')
            axes[axis] = values
            cursor += span
        expected_axes = set(range(3, 6))
        if expected == 9 and node < 3:
            expected_axes = set(range(3, 9)) if node else set()
        if cursor != pos + size or axes.keys() != expected_axes:
            raise ValueError(f'Unexpected hunter rig channel layout {slot}/{node}')
        curves.append(axes)
        pos += size
    if pos != length:
        raise ValueError(f'Unexpected MOT block length {slot}')
    frames = 1 + max(c[-1][1] for axes in curves for c in axes.values())
    return frames, (restart if repeat else None), curves


def _sample(keys, frame):
    i = bisect_right(keys, frame, key=lambda k: k[1])
    if i == 0 or i == len(keys):
        return keys[max(i - 1, 0)][0]
    a, t0, _, outgoing = keys[i - 1]
    b, t1, incoming, _ = keys[i]
    dt = t1 - t0
    u = (frame - t0) / dt
    # Cubic Hermite interpolation with tangents in source units per frame.
    return a + u * (dt * outgoing + u * (3 * (b - a) - dt * (2 * outgoing + incoming)
                                          + u * (2 * (a - b) + dt * (outgoing + incoming))))


def _rotations(axes, frames):
    result = []
    for frame in range(frames):
        rx, ry, rz = (_sample(axes[i], frame) * tau / 32768 for i in (3, 4, 5))
        x, y, z = sin(rx), sin(ry), sin(rz)
        a, b, c = cos(rx), cos(ry), cos(rz)
        # XYZW for Z * Y * X, with shortest-path sign continuity.
        q = (x*b*c - a*y*z, a*y*c + x*b*z, a*b*z - x*y*c, a*b*c + x*y*z)
        if result and sum(u*v for u, v in zip(q, result[-1])) < 0:
            q = tuple(-v for v in q)
        result.append(q)
    return result


def _translations(axes, frames):
    return [tuple(_sample(axes[k], f) / 16 for k in (6, 7, 8)) for f in range(frames)]


def import_tracks(payload):
    layers = _unpack(payload)
    source = getenv('FZ_RELINK_SOURCE')
    helper = (Path(source) / 'sdk/runtime-mod/rmod_grip.py' if source else
              Path(__file__).resolve().parents[2] / 'vendor/relink/rmod_grip.py')
    spec = spec_from_file_location('rmod_grip', helper)
    sdk = module_from_spec(spec)
    spec.loader.exec_module(sdk)
    tracks = []
    for slot, length in enumerate(LENGTHS, 190):
        frames, loop, lower = _layer(layers[slot], slot, 9)
        n, other_loop, upper = _layer(layers[slot+200], slot + 200, 12)
        if frames != length or n != length or loop != other_loop or loop != (0 if slot in (191, 194) else None):
            raise ValueError(f'Mismatched hunter pair {slot}/{slot+200}')
        legs = {j: _rotations(c, frames) for j, c in zip(BODY[:7], lower[2:], strict=True)}
        arms = {j: _rotations(c, frames) for j, c in zip(BODY[7:], upper, strict=True)}
        tracks.append(sdk.build_track(slot, frames, legs, arms, loop_from=loop,
                                      offsets=_translations(lower[2], frames),
                                      carrier_rotations=_rotations(lower[1], frames),
                                      carrier_offsets=_translations(lower[1], frames)))
    return tracks


if __name__ == '__main__':
    from argparse import ArgumentParser
    parser = ArgumentParser(description=__doc__)
    parser.add_argument('mot', type=Path, help='Reviewed decompressed em150 motion directory')
    parser.add_argument('out', type=Path, help='Destination for the twelve paired layers')
    args = parser.parse_args()
    raw = extract(args.mot)
    import_tracks(raw)
    args.out.write_bytes(raw)
    print(sha256(raw).hexdigest(), args.out.name)
