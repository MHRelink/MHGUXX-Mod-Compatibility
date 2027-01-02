"""Verify the em150 hunter curves and optionally drive the Relink Rust sampler."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'src/toa'))
from hunter_tracks import BODY, LENGTHS, import_tracks

# The canonical JSON was checked against independent male and female rig decodes.
REVIEWED = (
    '622f1ae83e5c7424968efdee1e330ebe64fe76f88e91c3eb85ce01a182172476',
    '21234cfb4ade447b0aa6123a6a8cd322a85d87e5ec6e3d04b4dcde24b31f30e1',
    'f9c4811fb26b755a745e411dd2674041d944a5e457ccb939111d220df18d2740',
    '9909f40d8a5b15a6b5c78ab0870f7c82a995b19ed00450aebbb751d8371ffefc',
    '3a0e3ee2858384117b066e648b1d152046dcab71890058b6bee1c0fdd432f0dd',
    'e61c657857bff97744485b68659a10fbe55c8e35f82b570532e5eec9d24fd73c',
)


def multiply(q, r):
    a, b, c, d = q
    x, y, z, w = r
    return (a*w+b*z-c*y+d*x, b*w+c*x-a*z+d*y, c*w+a*y-b*x+d*z, d*w-a*x-b*y-c*z)


def rotate(q, p):
    return multiply(multiply(q, (*p[:3], 0)), (-q[0], -q[1], -q[2], q[3]))[:3]


def error(q, p):
    return min(math.dist(q, p), math.dist([-k for k in q], p))


def reference(clip, directory):
    n, slot = clip['frames'], clip['id']
    if directory:
        raw = (directory/f'm-{slot}.raw').read_bytes()
        assert raw == (directory/f'f-{slot}.raw').read_bytes() and len(raw) == n*22*16
        source = list(struct.iter_unpack('<4f', raw))
    for i in range(n):
        if directory:
            carrier, delta, hips, pos, *body = source[i::n]
            offset = tuple(a+b for a, b in zip(rotate(carrier, pos), delta))
            yield dict(zip(BODY, [multiply(carrier, hips), *body], strict=True)), offset
        else:
            yield ({j['joint']: j['rotations'][i % len(j['rotations'])] for j in clip['joints']},
                   clip['offsets'][i % len(clip['offsets'])])


def sampler(relink, content):
    with TemporaryDirectory() as td:
        tmp = Path(td)
        (tmp/'src').mkdir()
        (tmp/'src/main.rs').write_bytes((ROOT/'tests/sample_toa_tracks.rs').read_bytes())
        path = json.dumps(str(relink.resolve()/'runtime/gu'), ensure_ascii=False)
        (tmp/'Cargo.toml').write_text('[package]\nname="fz-toa-check"\nversion="0.1.0"\nedition="2024"\n'
                                      '[dependencies]\nserde_json="1"\nrelink-gu={path='+path+'}\n')
        raw = subprocess.check_output(['cargo', 'run', '--offline', '--quiet', '--', content], cwd=tmp)
    return struct.iter_unpack('<I7f', raw)


def midpoint(q, r):
    sign = 1 if sum(a*b for a, b in zip(q, r)) >= 0 else -1
    v = [a+sign*b for a, b in zip(q, r)]
    return [a/math.hypot(*v) for a in v]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reference', type=Path, help='Optional independent m-190.raw ... f-195.raw rig export')
    parser.add_argument('--relink', type=Path, help='Run Bank::sample with the locally cached Cargo dependencies')
    args = parser.parse_args()
    build = Path(os.getenv('FZ_BUILD', ROOT/'build')).resolve()
    content = build/'runtime_mods/mhfz-em140/content.json'
    if not content.with_name('fz-monters.wasm').is_file():
        content = build/'runtime_mods/mhfz-em150/content.json'
    toa, = (m for m in json.loads(content.read_bytes())['monsters'] if m['id'] == 150)
    clips = toa['controller']['reaction_tracks']
    curves = (ROOT/'assets/toa/hunter.curves').read_bytes()
    assert clips == json.loads(json.dumps(import_tracks(curves)))
    assert len(clips) == 6 and sum(c['frames'] for c in clips) == 676
    actual = sampler(args.relink, content) if args.relink else None
    rotation = distance = samples = 0
    for k, clip in enumerate(clips):
        canonical = json.dumps(clip, separators=(',', ':')).encode()
        assert hashlib.sha256(canonical).hexdigest() == REVIEWED[k]
        n = clip['frames']
        assert (clip['id'], n) == (190+k, LENGTHS[k])
        assert clip.get('loop_from') == (0 if k in (1, 4) else None)
        keys = {j['joint']: j['rotations'] for j in clip['joints']}
        assert set(keys) == set(BODY) and len(keys) == 19 and 13 not in keys
        ref = list(reference(clip, args.reference))
        for i, (joints, xyz) in enumerate(ref):
            distance = max(distance, math.dist(xyz, clip['offsets'][i % len(clip['offsets'])]))
            for j, curve in keys.items():
                assert len(curve) in (1, n)
                q = curve[i % len(curve)]
                assert abs(math.hypot(*q)-1) < 1e-5
                rotation = max(rotation, error(q, joints[j]))
        if actual is None:
            continue
        for yaw in (0, 90, -73):
            theta = math.radians(yaw)/2
            turn = (0, math.sin(theta), 0, math.cos(theta))
            repeat = 'loop_from' in clip
            for step in range(2*n + 2*repeat):
                i = step//2 % n
                other = (i+1) % n if repeat else min(i+1, n-1)
                a, x = ref[i]
                b, y = ref[other]
                offset = [(p+q)*.5 for p, q in zip(x, y)] if step % 2 else x
                for j in sorted(BODY):
                    joint, *v = next(actual)
                    assert joint == j
                    q = midpoint(a[j], b[j]) if step % 2 else a[j]
                    expected = (0, 0, 0)
                    if not j:
                        q, expected = multiply(turn, q), rotate(turn, offset)
                    rotation = max(rotation, error(v[:4], q))
                    distance = max(distance, math.dist(v[4:], expected))
                samples += 1
    if actual is not None:
        assert next(actual, None) is None and samples == 4068
    assert rotation < 1e-5 and distance < 1e-4, (rotation, distance)
    print('PASS em150 | 676 frames, 19 joints, 2 loops, 6 approved curve digests')
    if args.reference or actual is not None:
        print(f'PASS em150 | {samples} Rust samples, max quaternion error {rotation:.3g}, max position error {distance:.3g}')


if __name__ == '__main__':
    if not __debug__:
        raise SystemExit('Enable assertions for these checks')
    main()
