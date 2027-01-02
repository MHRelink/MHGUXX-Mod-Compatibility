"""Build only W13 quest sound effects from the local Sunbreak switch data.
This is a coordination fixture. It never touches the live mods or hunter files.
"""
from collections import defaultdict
import argparse
import csv
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'01_plugins/rise_switch_axe'))
import feedback_source as fs
from build_weapon_audio import RISE_PAK, read_dump
from stage_cb_audio_balance import WAVE_TYPE, samples, short_rms, peak, native_loop_wave
from stage_cb_source_audio import loop_bounds

COMMON = 'pl_wp_i_gla_com'
WEAPON = ('pl_wp_i_gla_com', 'pl_wp_i_gla_epvsp')
WIRE = 'pl_wire_action'
BASE = r'sound\se\forge\rise_ig'
RESOURCE = BASE+r'\snd_ig'
BANKS = ('init', COMMON, WIRE, 'buff', 'ui_com')
# "madia" is the actual name of these two Switch banks. The additional
# com_khk_media file has no DIDX and supplies none of the selected WEMs.
MEDIA = ('pl_wp_i_gla_oneoff_110_media', COMMON+'_media', 'pl_wp_i_gla_epv_madia',
         'pl_wp_i_gla_epv_khk_madia', 'pl_wire_action_media', 'pl_wire_action_khk_media',
         'buff_khk_media', 'ui_com_media')
# Only the weapon, wiredash, switch and confirmation effects. The common
# movement, footstep, voice and cloth tracks belong to GU.
LEVELS = {
    1: (-27, -14), 2: (-22, -10), 5: (-22, -10), 6: (-26, -13),
    7: (-19, -9), 8: (-27, -14), 9: (-19, -9), 10: (-24, -11),
    12: (-22, -11), 16: (-21, -10), 18: (-23, -11), 23: (-22, -10),
    24: (-20, -9), 25: (-21, -10),
}
WIRE_KEYS = {9: 'CAST', 15: 'SWING', 16: 'REFUND', 24: 'RETURN', 26: 'HOLD',
             30: 'TAIL', 31: 'LOOP', 32: 'PULL'}
WIRE_LEVELS = {'CAST': (-23, -10), 'SWING': (-25, -11), 'REFUND': (-25, -12),
               'RETURN': (-24, -11), 'HOLD': (-23, -10), 'TAIL': (-24, -11),
               'LOOP': (-32, -14), 'PULL': (-24, -10)}
SPECIAL = {'SWAP': ('buff', 826545896, (-22, -10)), 'AIKI': ('buff', 867282596, (-22, -11)),
           'CONFIRM': ('ui_com', 2458617415, (-24, -13))}
# The W13 marking tree is resampled between its neutral and two limit angles.
# Retain the neutral sound ID. Only interpolate the matching event's timestamp.
AIM = {900: (129, 131, 1), 901: (129, 131, 2), 902: (129, 133, 1), 903: (129, 133, 2),
       904: (126, 127, 1), 905: (126, 127, 2), 906: (126, 128, 1), 907: (126, 128, 2)}


def task(path):
    path = path.resolve(strict=True)
    if path.parent != ROOT/'02_build/latest/runs' or not (path/'.mhgu-task').is_file():
        raise ValueError(path)
    return path


def table(path, columns, values):
    with path.open('w', encoding='utf-8-sig', newline='') as out:
        writer = csv.writer(out)
        writer.writerow(columns.split())
        writer.writerows(values)


def banks(run):
    src = run/'assets'
    src.mkdir(exist_ok=True)
    paths = ['sound/asset/pl/pl_wp/i_gla/eventlist/'+key+'.wel.11' for key in WEAPON]
    paths += ['sound/asset/pl/pl_com/eventlist/pl_wire_action.wel.11']
    paths += ['sound/wwise/'+key+'.bnk.2.nsw' for key in BANKS + MEDIA]
    needed = [p for p in paths if not (src/Path(p).name).is_file()]
    if needed:
        for path, data in read_dump(RISE_PAK.parent, needed).items():
            with (src/Path(path).name).open('xb') as f:
                f.write(data)
    tracks, ids = defaultdict(list), {}
    for index, key in enumerate((*WEAPON, WIRE)):
        data = (src/(key+'.wel.11')).read_bytes()
        if (len(data)-516) % 62:
            raise ValueError(key)
        for position, off in enumerate(range(516, len(data), 62)):
            trigger, event = struct.unpack_from('<II', data, off)
            if trigger != 0xffffffff:
                tracks[trigger].append((index, position))
                ids[index, position] = event
    db = {k: fs.graph(src, run, k) for k in BANKS}
    blobs = {}
    for name in MEDIA:
        blobs.update(fs.bank_media((src/(name+'.bnk.2.nsw')).read_bytes()))
    return tracks, ids, db, blobs


def timeline(source, tracks, ids, db):
    cues, names, ranges = [], {}, defaultdict(set)
    with (source/'slots.csv').open(encoding='utf-8-sig') as f:
        slots = {int(r['MOT']): int(r['frames']) for r in csv.DictReader(f)}
    # The chosen weapon switch is empty for com[13]. Do not substitute the
    # unsheathe/buzz of an unrelated gimmick model when this bank requests silence.
    if ids[0, 13] != 3275147427 or fs.leaves(db[COMMON], ids[0, 13]):
        raise ValueError('changed model switch')
    for index, levels in LEVELS.items():
        names['IG'+str(index)] = COMMON, ids[0, index], levels
    names['EPV16'] = COMMON, ids[1, 16], (-21, -10)
    for index, label in WIRE_KEYS.items():
        names[label] = WIRE, ids[2, index], WIRE_LEVELS[label]
    names.update(SPECIAL)
    def record(mot, frame, trig, stop=False):
        for bank, idx in tracks.get(trig, ()):
            if bank == 0 and idx == 13:
                continue
            if bank == 2:
                if idx in (29, 30, 31):
                    if stop != (idx != 31):
                        raise ValueError((mot, frame, trig))
                    ranges[mot, frame].add(idx)
                    continue
                label = WIRE_KEYS[idx]
            else:
                label = ('EPV' if bank else 'IG')+str(idx)
            # The Switch MOT 618 uses 107.003 for the frame 107 cue.
            if stop or label not in names or abs(frame-round(frame)) > .005:
                raise ValueError((mot, frame, trig, label))
            cues.append((mot, round(frame), label, trig))
    with (source/'source_events.csv').open(encoding='utf-8-sig') as f:
        for row in csv.DictReader(f):
            mid = int(row['MOT'])
            if mid in slots and mid >= 100 and row['property'] == '_TriggerId':
                record(mid, float(row['frame']), int(row['value']) & 0xffffffff)
    p = source/'wire.motlist.528'
    for motion in fs.codec.parse(p.read_bytes(), label=p.name).slots:
        mid = 1000+motion.motion_id
        if mid not in slots or not motion.payload:
            continue
        for seq in motion.payload.value.sequences:
            for track in fs.nodes(seq.clip.root):
                for prop in track.properties:
                    if prop.name in ('_TriggerId', '_StopTriggerId'):
                        for k in prop.keys:
                            record(mid, k.frame, k.value, prop.name == '_StopTriggerId')
    if set(ranges) != {(1062, 6), (1062, 404), (1063, 0), (1063, 261)} or any(
            group != {29, 30, 31} for group in ranges.values()):
        raise ValueError(ranges)
    begin, = [key for key, args in tracks.items() if (2, 31) in args]
    for mid, frame in ((1062, 6), (1063, 0)):
        cues.append((mid, frame, 'LOOP', begin))
    for mid, (neutral, limit, step) in AIM.items():
        other = {name: f for m, f, name, trigger in cues if m == limit}
        for m, f, name, trig in tuple(cues):
            if m == neutral:
                frame = round((f*(3-step)+other.get(name, f)*step)/3)
                cues.append((mid, frame, name, trig))
    # Two source timestamps are beyond the W13 carrier. Retiming them to
    # the last pose or forwarding them into the next action is audible.
    outside = {row for row in cues if not 0 <= row[1] < slots[row[0]]}
    if outside != {(123, 19, 'IG16', 3072695950), (195, 114, 'IG1', 287183821)}:
        raise ValueError(outside)
    cues = [row for row in cues if row not in outside]
    if len(cues) != len(set(cues)):
        raise ValueError('duplicate keys')
    return names, sorted(cues)


def mix_gain(label, gain, peak_db):
    # SWAP can coincide with AIKI, a refund and CONFIRM in one tick.
    # Keep room for this stack, and avoid a loud sustained hang loop.
    lifts = {'LOOP': 1.5, 'SWAP': 3., 'AIKI': 2.5, 'CONFIRM': 2.,
             'REFUND': 2., 'IG1': 5., 'IG8': 5., 'IG18': 5.}
    lift = lifts.get(label, 4.5 if label in WIRE_LEVELS else 3.5)
    return min(gain + lift, -6.5 - peak_db)


def compile_bank(run, source):
    tracks, ids, db, audio = banks(run)
    names, cues = timeline(source, tracks, ids, db)
    print('W13', len(cues), 'keys on', len(set(c[0] for c in cues)), 'motions')
    work = run/'effects'
    work.mkdir(exist_ok=True)
    voices, layout, pitch, index = [], {}, {}, {}
    for label, (bank, event, _) in names.items():
        start = len(voices)
        graph = db[bank]
        for leaf in fs.leaves(graph, event):
            wem, = fs.fields(graph[leaf], 'sourceID')
            cents = fs.hierarchy(graph, db['init'], leaf)['pitch_cents']
            if wem not in audio or pitch.setdefault(wem, cents) != cents:
                raise ValueError((label, event, wem, cents))
            layout[len(voices)] = [(wem, 0.)]
            voices.append((label, event, wem))
        if not 0 < len(voices)-start <= 3:
            raise ValueError((label, start, len(voices)))
        index[label] = start, len(voices)-start
    media = {k: audio[k] for k in pitch}
    raw = work/'raw.arc'
    fs.write_audio(raw, media, fs.GU, work, events=layout, resource=RESOURCE,
                   pitch_by_wem=pitch, first_key=36, downmix_channels=1)
    blob = raw.read_bytes()
    parts = fs.entries(blob)
    key = RESOURCE.replace('\\', '/'), fs.REQUEST_TYPE
    flags, data = parts[key]
    req = bytearray(data)
    levels = []
    for i, (label, event, wem) in enumerate(voices):
        wavekey = BASE.replace('\\', '/')+'/wav/w'+str(wem), WAVE_TYPE
        wf, wave = parts[wavekey]
        if label == 'LOOP':
            wave, _ = native_loop_wave(wave, work/(str(wem)+'.wav'), loop_bounds(media[wem]))
            parts[wavekey] = wf & 0xc0000000 | len(wave), wave
        pcm = samples(wave)
        target, limit = names[label][2]
        rms, top = short_rms(pcm), peak(pcm)
        gain = mix_gain(label, min(target-rms, limit-top), top)
        struct.pack_into('<2f', req, 52+132*i+36, gain, gain)
        levels.append((i, label, event, wem, pitch[wem], round(gain, 2),
                       round(rms+gain, 2), round(top+gain, 2)))
    # A type 2 request is specific to the actor and this loop.
    start = 52+132*index['LOOP'][0]
    stop = req[start:start+132]
    stop[8] = 2
    index['STOP'] = len(voices), 1
    struct.pack_into('<H', stop, 0, len(voices))
    count = len(voices)+1
    directory = 52+132*len(voices)
    req[directory:directory] = stop
    directory += 132
    struct.pack_into('<I', req, 8, count)
    struct.pack_into('<I', req, directory, directory+4)
    end = (directory+len(RESOURCE)+5+15) & ~15
    struct.pack_into('<5I', req, 32, directory, end, end, end, end)
    parts[key] = flags & 0xc0000000 | end, bytes(req[:end]).ljust(end, b'\0')
    out = run/'sound/arc/forge/rise_ig_se.arc'
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open('xb') as f:
        f.write(fs.repack(blob, parts))
    table(run/'w13-sound-levels.csv', 'request label event wem cents gain rms80_dbfs peak_dbfs', levels)
    table(run/'w13-sound-keys.csv', 'MOT frame label trigger event first count',
          ((mid, frame, label, key, names[label][1], *index[label]) for mid, frame, label, key in cues))
    with (run/'ig_se.h').open('w', encoding='utf-8') as f:
        print('enum {', ','.join('IG_SE_%s=%d'%(k,v[0]) for k,v in index.items()),
              ', IG_SE_REFUNDS=%d, IG_SE_COUNT=%d, IG_SE_PARTS=%d };' %
              (index['REFUND'][1], count, len(parts)), file=f)
        print('static const struct RiseSeKey ig_audio_keys[]={', file=f)
        for mid, frame, label, _ in cues:
            print(' {%d,%d,%d,%d},'%(mid, frame, *index[label]), file=f)
        print('};', file=f)
    print(len(media), 'non-musical sounds', len(parts), 'members', count, 'requests',
          'max dBFS per sample', max(r[-1] for r in levels))


if __name__ == '__main__':
    cli = argparse.ArgumentParser()
    cli.add_argument('run', type=Path)
    cli.add_argument('source', type=Path)
    args = cli.parse_args()
    compile_bank(task(args.run), task(args.source))
