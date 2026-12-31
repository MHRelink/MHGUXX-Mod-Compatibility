"""Read W13 camera tracks from locally prepared motions. Use W02's lens format."""
import csv
from collections import Counter
from itertools import groupby
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
PLUGINS = HERE.parent
sys.path[:0] = [str(PLUGINS / 'rise_insect_glaive'), str(PLUGINS / 'rise_hammer')]
from motions_ig import BODY, MHR_MOTION_FORMAT_CODEC, walk
from view_tracks import timeline, curves, lanes


def read(source):
    with (source/'slots.csv').open(encoding='utf-8-sig') as stream:
        selected = {int(row['MOT']) for row in csv.DictReader(stream)}
    for bias, name in ((0, BODY), (1000, 'wire.motlist.528'), (2000, 'field.motlist.528')):
        doc = MHR_MOTION_FORMAT_CODEC.parse((source/name).read_bytes(), label=name)
        for slot in doc.slots:
            if not slot.payload or bias+slot.motion_id not in selected:
                continue
            for sequence in slot.payload.value.sequences:
                for track in walk(sequence.clip.root):
                    if 'PlayerMotionCameraTrack_' not in track.name:
                        continue
                    kind = track.name.split('PlayerMotionCameraTrack_')[-1]
                    for frame, values in timeline(track):
                        if values.get('Enable', True):
                            yield bias+slot.motion_id, frame, kind, values


def collect(events):
    offsets, vibrations, springs = [], [], []
    seen = set()
    for mid, frame, kind, v in events:
        key = mid, frame, kind
        if key in seen or v.get('IsAimModeOnly') or v.get('IsNoAimModeOnly'):
            raise ValueError(key)
        seen.add(key)
        near = 100*v['CheckGroundCancelLength'] if v.get('IsNearGroundCancel') else 0.
        if kind in lanes[:2]:
            lane = lanes.index(kind)
            label = ('CameraOfsAdd.', 'TargetOfsAdd.')[lane]
            xyz = [100*v[label+k] for k in 'xyz']
            offsets.append((mid, frame, lane, curves.index(v['CurveType']), v['Time'], near, *xyz))
        elif kind in ('CameraVibration', 'CameraVibration_A'):
            pos, roll = 'ParamPosition.', 'ParamRoll.'
            if (near or v['Priority'] != 'Normal' or v[roll+'CurveType'] != 'Linear' or
                    v[pos+'CurveType'] not in ('Linear', 'OutQuart') or
                    any(value for name, value in v.items() if 'ConditionFlgs.' in name) or
                    any(not v[p+'IsUse'] or v[p+'StartTime'] for p in (pos, roll))):
                raise ValueError(key)
            xyz = [v[pos+'Amplitude.'+k] for k in 'xyz']
            quart = int(v[pos+'CurveType'] == 'OutQuart')
            vibrations.append((mid, frame, v[pos+'EndTime'], v[pos+'Frequency'], *xyz, quart,
                               v[roll+'EndTime'], v[roll+'Frequency'], v[roll+'RollDegree']))
        elif kind == 'SpringConstantAxis':
            # Spring coefficients are not metre offsets. Keep a separate source record.
            springs.append((mid, frame, v['AxisType'], v['Time'],
                            *(v['SpringConstantAxis.'+k] for k in 'xyz')))
        else:
            raise ValueError(key)
    if ([sum(q[2] == i for q in offsets) for i in (0, 1)] != [33, 20] or
            sorted(q[:2] for q in vibrations) != [(176, 3), (195, 42), (203, 4)] or len(springs) != 43):
        raise ValueError('confirm the W13 source and slot selection')
    return sorted(offsets), sorted(vibrations), sorted(springs)


def gu_framing(offsets):
    """Adapt the descending thrust to the shorter GU camera.
    Keep event ages, easing, near-ground checks and impact cues unaltered.
    """
    adjusted = []
    for mid, frame, lane, ease, duration, near, x, y, z in offsets:
        if mid in (173, 174, 175, 176, 177):
            if lane == 0:
                assert x == y == 0 and z in (-300., -200., 0.)
                z /= 3.
            else:
                assert lane == 1 and x == z == 0 and y == -50.
                y *= .25
        adjusted.append((mid, frame, lane, ease, duration, near, x, y, z))
    assert sum(a != b for a,b in zip(offsets, adjusted)) == 7
    return adjusted


def emit(events, out, framing=False):
    if (out.resolve() != out or out.parent != PLUGINS.parent/'02_build/latest/runs'
            or not (out/'.mhgu-task').is_file()):
        raise ValueError(out)
    offsets, vibrations, springs = collect(events)
    if framing:
        offsets = gu_framing(offsets)
    for name, header, rows in (
            ('w13-offsets', 'MOT frame lane ease duration near x y z', offsets),
            ('w13-impulses', 'MOT frame life hz x y z quart roll_span roll_hz roll_degrees', vibrations),
            ('w13-springs', 'MOT frame axis duration x y z', springs)):
        with (out/(name+'.csv')).open('x', encoding='utf-8-sig', newline='') as f:
            writer = csv.writer(f)
            writer.writerow(header.split())
            writer.writerows(rows)
    with (out/'hm_lens.h').open('x', encoding='ascii', newline='\n') as f:
        for typename, name, rows in (('HammerViewKey', 'view_keys', vibrations),
                                     ('HammerLensKey', 'lens_keys', offsets)):
            print('static const struct', typename, name+'[]={', file=f)
            for row in rows:
                fields = [f'{x:.7f}f' if isinstance(x, float) else str(x) for x in row]
                print('{'+','.join(fields)+'},', file=f)
            print('};', file=f)
    print('W13 camera offsets', len(offsets), 'pulses', len(vibrations), 'springs recorded', len(springs))


def contact_keys(source, out):
    """Resolve the author's PlayerHitAction2 entry before expanding hit-ID renewals."""
    from ig_source import parse_rsz, s
    if (out.resolve() != out or out.parent != PLUGINS.parent/'02_build/latest/runs'
            or not (out/'.mhgu-task').is_file()):
        raise ValueError(out)
    bank = out/'vibrationparamlist_player.user.2'
    if not bank.exists():
        s.extract(out, ['camera/userdata/vibrationdata/'+bank.name])
    raw = bank.read_bytes()
    objects, _ = parse_rsz(raw, raw.index(b'RSZ\0'))
    levels = []
    for ref in objects[-1]['fields']['_ParamList'][:2]:
        pair = objects[ref]['fields']
        pos = objects[pair['_ParamPosition']]['fields']
        roll = objects[pair['_ParamRoll']]['fields']
        x, y, z, _ = pos['_Amplitude']
        if x or z or not pos['_IsUse'] or roll['_IsUse'] or pos['_StartTime'] or not 0 < y < 1:
            raise ValueError(pair)
        levels.append((pos['_EndTime'], pos['_Frequency'], y, {11: 1, 8: 2}[pos['_CurveType']]))
    fsm = json.loads((source/'fsm.json').read_text(encoding='utf-8'))
    requests = json.loads((source/'hits.json').read_text(encoding='utf-8'))
    with (source/'attack_windows.csv').open(encoding='utf-8-sig') as stream:
        windows = list(csv.DictReader(stream))
    records, codes = [], {}
    for node, group in groupby(windows, key=lambda r: int(r['node'])):
        actions = [v for k, v in fsm[node][1] if k == 'PlayerHitAction2']
        groups = groupby(group, key=lambda r: int(r['request']))
        for action, (req, rows) in zip(actions, groups, strict=True):
            count = len(list(rows))
            typ = action['_CameraType']
            if (action['_hitIndex'] != req or count != 1+len(requests[req]['_HitIDUpdateDelaies'])
                    or typ not in (-1, 0, 1) or codes.setdefault(req, typ) != typ):
                raise ValueError((node, req, count, typ))
            records.append((node, req, count, typ))
    if Counter(x[-1] for x in records) != {-1: 46, 0: 14, 1: 3}:
        raise ValueError('review W13 contacts')
    with (out/'w13-contacts.csv').open('x', encoding='utf-8-sig', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(('node', 'request', 'windows', 'camera'))
        writer.writerows(records)
    with (out/'ig_contact_lens.h').open('x', encoding='ascii', newline='\n') as f:
        print('static const struct HammerViewKey ig_pulses[]={', file=f)
        for key, (life, hz, y, decay) in enumerate(levels):
            print(f'{{0,{key},{life:.6f}f,{hz:.6f}f,0.f,{y:.6f}f,0.f,{decay},0.f,0.f,0.f}},', file=f)
        print('};\nstatic const unsigned char ig_feedback[]={', file=f)
        for req, typ in sorted(codes.items()):
            if typ >= 0:
                print(f'[{req}]={typ+1},', file=f)
        print('};', file=f)
    print('W13 contact keys', len(records), 'registers', len(windows), 'preset count', len(levels))


if __name__ == '__main__':
    source = Path(sys.argv[1])
    out = Path(sys.argv[2]).resolve()
    emit(read(source), out, framing='--gu-framing' in sys.argv[3:])
    if '--contacts' in sys.argv[3:]:
        contact_keys(source, out)
